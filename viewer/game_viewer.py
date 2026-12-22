"""Draws the Shooter vs Avoider game from the state the LPC1768 sends over serial."""

import argparse
import sys

import pygame
import serial

BAUD = 115200

LOGICAL_W = 160
LOGICAL_H = 128
WINDOW_W  = 800
WINDOW_H  = 640


def parse_line(line):
    """Parse one line from the board:

        G:<state> S:<shooter_y> A:<avoider_y> M:<mode> B:<active>,<x>,<y>;... T:<ms>

    Returns (state, shooter_y, avoider_y, mode, bullets, score_ms), or None if the
    line is incomplete or is not a game line.
    """
    try:
        fields = dict(part.split(":", 1) for part in line.split())
        bullets = []
        for entry in fields["B"].split(";"):
            active, x, y = (int(v) for v in entry.split(","))
            if active:
                bullets.append((x, y))
        return (int(fields["G"]), int(fields["S"]), int(fields["A"]),
                int(fields["M"]), bullets, int(fields["T"]))
    except (KeyError, ValueError):
        return None


def sx(x):
    return int(x * WINDOW_W / LOGICAL_W)

def sy(y):
    return int(y * WINDOW_H / LOGICAL_H)

SHOOTER_X = 10
AVOIDER_X = 150

def draw_shooter(screen, y):
    # Red "ship": triangle
    cx = SHOOTER_X
    w  = 12
    h  = 18
    pts = [
        (sx(cx),      sy(y)),             # left center
        (sx(cx + w),  sy(y - h//2)),      # nose top-right
        (sx(cx + w),  sy(y + h//2)),      # nose bottom-right
    ]
    pygame.draw.polygon(screen, (255, 60, 60), pts)
    # little engine glow
    pygame.draw.circle(screen, (255, 180, 0), (sx(cx), sy(y)), 4)

def draw_avoider(screen, y):
    # Bright green "orb": circle with outline
    r = 12
    center = (sx(AVOIDER_X), sy(y))
    pygame.draw.circle(screen, (0, 220, 60), center, r)
    pygame.draw.circle(screen, (0, 80, 20), center, r, 2)
    # eyes
    eye_offset_x = 4
    eye_offset_y = 3
    pygame.draw.circle(screen, (0, 0, 0),
                       (center[0] - eye_offset_x, center[1] - eye_offset_y), 2)
    pygame.draw.circle(screen, (0, 0, 0),
                       (center[0] - eye_offset_x, center[1] + eye_offset_y), 2)

def draw_bullet(screen, x, y):
    pygame.draw.circle(screen, (255, 255, 0), (sx(x), sy(y)), 5)

def draw_frame(screen, font_big, font_small, game):
    state, shooter_y, avoider_y, mode, bullets, score_ms = game

    screen.fill((0, 0, 0))

    # Bullets
    for bx, by in bullets:
        draw_bullet(screen, bx, by)

    # Shooter & Avoider
    draw_shooter(screen, shooter_y)
    draw_avoider(screen, avoider_y)

    # Fire mode overlay (top-left)
    mode_text = "Mode: AUTO" if mode == 1 else "Mode: MANUAL"
    mode_surface = font_small.render(mode_text, True, (255, 255, 255))
    screen.blit(mode_surface, (10, 10))

    # UI overlays based on game state
    if state == 0:  # WAIT_START
        text = font_big.render("Press START button", True, (255, 255, 255))
        rect = text.get_rect(center=(WINDOW_W // 2, WINDOW_H // 2))
        screen.blit(text, rect)
        sub = font_small.render("(on LPC board)", True, (200, 200, 200))
        rect2 = sub.get_rect(center=(WINDOW_W // 2, WINDOW_H // 2 + 40))
        screen.blit(sub, rect2)

    elif state == 2:  # GAME_OVER
        score_s = score_ms / 1000.0
        over = font_big.render("GAME OVER", True, (255, 50, 50))
        rect = over.get_rect(center=(WINDOW_W // 2, WINDOW_H // 2 - 40))
        screen.blit(over, rect)

        score_text = font_small.render(
            f"Avoider score: {score_s:.1f} s", True, (255, 255, 255)
        )
        rect2 = score_text.get_rect(center=(WINDOW_W // 2, WINDOW_H // 2 + 10))
        screen.blit(score_text, rect2)

        hint = font_small.render("Press START to play again", True, (200, 200, 200))
        rect3 = hint.get_rect(center=(WINDOW_W // 2, WINDOW_H // 2 + 50))
        screen.blit(hint, rect3)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="serial port of the board, e.g. COM14 or /dev/ttyACM0")
    args = parser.parse_args()

    try:
        ser = serial.Serial(args.port, BAUD, timeout=0.1)
    except serial.SerialException as e:
        sys.exit(f"Could not open serial port {args.port}: {e}")

    pygame.init()
    screen = pygame.display.set_mode((WINDOW_W, WINDOW_H))
    pygame.display.set_caption("Shooter vs Avoider (from LPC1768)")
    font_big = pygame.font.SysFont(None, 64)
    font_small = pygame.font.SysFont(None, 32)

    game = (0, LOGICAL_H // 2, LOGICAL_H // 2, 0, [], 0)
    try:
        while not any(event.type == pygame.QUIT for event in pygame.event.get()):
            # Each line is one frame, so waiting for it also paces the loop
            game = parse_line(ser.readline().decode(errors="ignore")) or game
            draw_frame(screen, font_big, font_small, game)
            pygame.display.flip()
    except serial.SerialException as e:
        print(f"Lost connection to the board: {e}", file=sys.stderr)
    finally:
        ser.close()
        pygame.quit()


if __name__ == "__main__":
    main()
