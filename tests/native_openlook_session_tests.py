#!/usr/bin/env python3
"""Quit a used Vision window through olwm in the real OPEN LOOK session.

UAT-COL-005 (and its Settings counterpart, COL-001): the window is opened,
used, left open for a while and then closed with Quit from olwm's own window
menu, exactly as a user does it in the F5 Xephyr session. The whole native window must disappear (not just
some of its controls), the owner must stay alive and usable, and the program
must still exit cleanly afterwards.

olwm grabs the nested server while its menu is up, so pointer input is
injected into the parent display that hosts Xephyr, not into the session.

Arguments: <input driver> <vision> <artifact directory> [scenario]
"""

import os
from pathlib import Path
import subprocess
import sys
import time

MAIN = "Vision Native Feature Gallery"

# Each scenario: Vision start-up flag, window title, and the clicks a user
# makes, as fractions of the window's client size.
SCENARIOS = {
    # Select an icon, disclose Colors, select a tree leaf.
    "collections": ("--collections", "Vision Collection Controls",
                    [(0.196, 0.212), (0.041, 0.822), (0.632, 0.202)]),
    # COL-001: navigator focus followed by editor focus must not leave
    # XView's shared focus indicator attached to a retiring panel.
    "settings": ("--settings", "Vision Settings and Pickers",
                 [(0.15, 0.6), (0.4, 0.6)]),
    # User sequence: Dates, open/close calendar, Time, increment, Quit.
    # Coordinates are fractions of the fixed 760x430 Vision client.
    "pickers": ("--settings", "Vision Settings and Pickers",
                [(45 / 760, 99 / 430), (308 / 760, 124 / 430),
                 (308 / 760, 124 / 430), (45 / 760, 117 / 430),
                 (273 / 760, 115 / 430)]),
}
# olwm opens the window menu with its default item (Close) under the
# pointer; Quit is the last item, 132 pixels below.
QUIT_ITEM = (30, 132)


def free_display(first, last):
    for number in range(first, last + 1):
        if not Path(f"/tmp/.X11-unix/X{number}").exists() and \
                not Path(f"/tmp/.X{number}-lock").exists():
            return f":{number}"
    raise RuntimeError("no free X display")


class session:
    def __init__(self, driver, nested, parent):
        self.driver = driver
        self.nested = dict(os.environ, DISPLAY=nested)
        self.parent = dict(os.environ, DISPLAY=parent)

    def query(self, *arguments):
        result = subprocess.run([self.driver, *arguments], env=self.nested,
                                capture_output=True, text=True, timeout=10)
        return result.stdout.split() if result.returncode == 0 else None

    def count(self, title):
        values = self.query("count", title)
        return int(values[0]) if values else -1

    def geometry(self, title):
        values = self.query("geometry", title)
        if not values:
            raise AssertionError(f"{title} is not on screen")
        return tuple(int(value) for value in values)

    def pointer(self, *arguments):
        subprocess.run([self.driver, *map(str, arguments)], env=self.parent,
                       check=True, timeout=10)

    def wait_for(self, predicate, seconds):
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            if predicate():
                return True
            time.sleep(0.2)
        return predicate()

    def olwm_quit(self, title):
        x, y, w, _ = self.geometry(title)
        press = (x + min(215, w // 3), y - 15)
        self.pointer("press", *press, 3)
        time.sleep(1)
        self.pointer("move", press[0] + QUIT_ITEM[0], press[1] + QUIT_ITEM[1] - 12)
        time.sleep(0.3)
        self.pointer("move", press[0] + QUIT_ITEM[0], press[1] + QUIT_ITEM[1])
        time.sleep(0.5)
        self.pointer("release", 3)


def main():
    driver, vision, artifacts = sys.argv[1], sys.argv[2], Path(sys.argv[3])
    scenario = sys.argv[4] if len(sys.argv) > 4 else "collections"
    flag, window, clicks = SCENARIOS[scenario]
    artifacts.mkdir(parents=True, exist_ok=True)
    nested = free_display(120, 199)
    environment = dict(os.environ, OPENLOOK_DISPLAY=nested, OPENLOOK_SCREEN="1024x768",
                       ASAN_OPTIONS="detect_leaks=0")
    log_path = artifacts / "vision.log"
    with open(log_path, "w") as log:
        program = subprocess.Popen(["openlook-xephyr", vision, flag],
                                   env=environment, stdout=log, stderr=subprocess.STDOUT)
    desk = session(driver, nested, os.environ["DISPLAY"])
    failure = None
    try:
        if not desk.wait_for(lambda: desk.count(window) == 1 and
                             desk.count(MAIN) == 1, 40):
            raise AssertionError(f"Vision did not open its main window and {window}")
        x, y, w, h = desk.geometry(window)
        for index, (fx, fy) in enumerate(clicks):
            desk.pointer("click", int(x + fx * w), int(y + fy * h))
            time.sleep(0.8)
            if scenario == "pickers":
                subprocess.run(["xwd", "-root", "-silent", "-out",
                                str(artifacts / f"step-{index + 1}.xwd")],
                               env=desk.nested, check=True, timeout=10)
        time.sleep(3)

        desk.olwm_quit(window)
        if not desk.wait_for(lambda: desk.count(window) == 0, 8):
            raise AssertionError(f"olwm Quit left {window} on screen")
        if program.poll() is not None:
            raise AssertionError(f"quitting {window} ended the program")
        if desk.count(MAIN) != 1:
            raise AssertionError(f"quitting {window} removed the main window")

        desk.olwm_quit(MAIN)
        try:
            code = program.wait(timeout=20)
        except subprocess.TimeoutExpired:
            raise AssertionError("the main window ignored olwm Quit after the collection window closed")
        if code != 0:
            raise AssertionError(f"Vision exited with status {code}")
    except AssertionError as error:
        failure = str(error)
        subprocess.run(["xwd", "-root", "-silent", "-out", str(artifacts / "failure.xwd")],
                       env=desk.nested, timeout=10)
    finally:
        if program.poll() is None:
            program.terminate()
            try:
                program.wait(timeout=10)
            except subprocess.TimeoutExpired:
                program.kill()
    output = log_path.read_text(errors="replace")
    if failure is None and "AddressSanitizer" in output:
        failure = "AddressSanitizer reported an error"
    if failure is None and any(message in output for message in (
            "Notifier error: Unknown client", "invalid object (not a pointer)")):
        failure = "XView reported a stale resource during teardown"
    if failure:
        print(f"OPEN LOOK {scenario} Quit failed: {failure}", file=sys.stderr)
        print(output[-4000:], file=sys.stderr)
        return 1
    print(f"OPEN LOOK {scenario} Quit: window removed, owner alive, clean exit")
    return 0


if __name__ == "__main__":
    sys.exit(main())
