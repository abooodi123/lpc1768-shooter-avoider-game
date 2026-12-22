#include "mbed.h"
#include "VL53L4CD_api.h"
#include "game.h"

#include <cstring>

BufferedSerial pc(USBTX, USBRX, 115200);

// The I2C bus is defined in the VL53L4CD driver's platform.cpp
extern I2C i2c;

AnalogIn joystick(p15);             // vertical axis
DigitalIn btn_start(p17, PullUp);   // buttons read 0 while pressed
DigitalIn btn_fire(p18, PullUp);
DigitalIn btn_mode(p19, PullUp);

static const Dev_t TOF_ADDRESS = 0x52;   // 8-bit I2C address

// Reports a press once, on the frame where the button goes down.
class PressDetector {
public:
    explicit PressDetector(DigitalIn &pin) : _pin(pin), _was_pressed(false) {}

    bool pressed() {
        bool now = (_pin.read() == 0);
        bool edge = now && !_was_pressed;
        _was_pressed = now;
        return edge;
    }

private:
    DigitalIn &_pin;
    bool _was_pressed;
};

static void halt(const char *message) {
    pc.write(message, strlen(message));
    while (true) {
        ThisThread::sleep_for(1s);
    }
}

static void tof_start() {
    uint16_t id = 0;
    i2c.frequency(400000);

    if (VL53L4CD_GetSensorId(TOF_ADDRESS, &id) != VL53L4CD_ERROR_NONE) {
        halt("ToF sensor not found\r\n");
    }
    if (VL53L4CD_SensorInit(TOF_ADDRESS) != VL53L4CD_ERROR_NONE) {
        halt("ToF sensor init failed\r\n");
    }
    if (VL53L4CD_SetRangeTiming(TOF_ADDRESS, 50, 0) != VL53L4CD_ERROR_NONE) {
        halt("ToF timing setup failed\r\n");
    }
    if (VL53L4CD_StartRanging(TOF_ADDRESS) != VL53L4CD_ERROR_NONE) {
        halt("ToF start failed\r\n");
    }
}

// Returns true and fills distance_mm when a new valid measurement is available.
static bool tof_read(uint16_t &distance_mm) {
    uint8_t ready = 0;
    if (VL53L4CD_CheckForDataReady(TOF_ADDRESS, &ready) != VL53L4CD_ERROR_NONE || !ready) {
        return false;
    }

    VL53L4CD_ResultsData_t result;
    VL53L4CD_Error status = VL53L4CD_GetResult(TOF_ADDRESS, &result);
    VL53L4CD_ClearInterrupt(TOF_ADDRESS);
    if (status != VL53L4CD_ERROR_NONE || result.range_status != 0) {
        return false;
    }

    distance_mm = result.distance_mm;
    return true;
}

int main() {
    Game game;
    PressDetector start(btn_start);
    PressDetector fire(btn_fire);
    PressDetector mode(btn_mode);

    tof_start();

    while (true) {
        if (start.pressed()) {
            game.start();
        }
        if (fire.pressed()) {
            game.fire();
        }
        if (mode.pressed()) {
            game.toggle_fire_mode();
        }

        uint16_t distance_mm;
        if (tof_read(distance_mm)) {
            game.set_avoider_distance(distance_mm);
        }

        game.update(joystick.read());

        char line[96];
        int length = game.serialize(line, sizeof(line));
        pc.write(line, length);

        ThisThread::sleep_for(chrono::milliseconds(FRAME_MS));
    }
}
