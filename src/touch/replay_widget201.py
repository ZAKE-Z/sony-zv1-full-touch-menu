"""Replay the local ZV-1 menu fixtures in a fresh WidgetSystem QEMU run."""
import argparse
import re
import sys
import time
from widget201 import ROOT, CANDIDATES

sys.path.insert(0, str(ROOT / "tools"))
from vm_touch import Camera


def replay(profile, tag, keyboard=False):
    if not re.fullmatch(r"w[a-z0-9]{1,8}", tag):
        raise ValueError(tag)
    c = Camera(ROOT / "build/vmtouch/nt", "zv1", tag)
    c.serial.settimeout(60)
    digest = c.shell("busybox sha256sum /usr/lib/libObj.so")
    if CANDIDATES[profile] not in digest:
        raise ValueError("unexpected VM image")
    c.shell("test ! -e /tmp_bt/mods/MenuTouchFull.mod")
    c.shell("! busybox grep -E 'zv1_preload|libzv1touch|mlv2' /proc/$(busybox pidof im.elf)/maps")

    def frame(label, expected, point=None):
        if point:
            c.touch([point])
        # Slow virtual LCD redraws can expose partial rows during transitions.
        end = time.monotonic()+45
        while True:
            if point:
                time.sleep(3)
            actual = c.frame(tag + "_" + label)
            if actual == expected:
                print(label, actual, flush=True)
                return
            if time.monotonic() >= end:
                raise ValueError(f"{label}: wanted {expected}, saw {actual}")
            if not point:
                time.sleep(2)

    frame("start", "2872e77fd0780612")
    if keyboard:
        # Default file prefix is already at the three-character limit.
        # Enter the editor, then use only LCD taps for deletion and input.
        frame("setup5", "728a9342eb3d9103", (347,451))
        frame("files", "4164f7e40ae3ab2d", (200,150))
        frame("prefix", "2163722531bcd704", (200,200))
        print("Press the center key in the VM to open the keyboard.", flush=True)
        frame("keyboard", "c75e9362475733b6")
        frame("delete", "2e857bf2062e078c", (542,180))
        frame("abc", "65305e99c1fddf16", (246,180))
        frame("delete2", "2e857bf2062e078c", (542,180))
        frame("def", "aa5b6f4be882f0b2", (394,180))
        frame("cancel", "2163722531bcd704", (485,428))
        return
    if profile == "stock":
        frame("network", "d9eabe08af4bf9b0", (235, 32))
        frame("mobile", "5107ce98ccca36e3", (210, 300))
        frame("choice", "f5971095f39478d2", (140, 150))
        frame("on", "f018cfb28ec333e5", (145, 119))
        frame("choice2", "7226bbb4a65a73fe", (140, 150))
        frame("off", "5107ce98ccca36e3", (145, 169))
        frame("back", "c0962d80284aea9f", (602, 450))
        c.touch([(510, 290), (402, 290), (300, 290), (150, 290)])
        frame("swipe", "8a19fca62c2064c2")
    else:
        frame("network", "5f2cbb1abb17cb73", (235, 32))
        frame("ftp", "7a6594dabd73888e", (210, 250))
        frame("choice", "726a384e5fe777fb", (140, 150))
        frame("off", "7a6594dabd73888e", (145, 169))
        frame("back", "b396bb26bd7e4f22", (602, 450))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("profile", choices=CANDIDATES)
    parser.add_argument("tag")
    parser.add_argument("--keyboard", action="store_true")
    args = parser.parse_args()
    replay(args.profile, args.tag, args.keyboard)
