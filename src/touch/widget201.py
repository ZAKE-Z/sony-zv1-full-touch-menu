"""Build the offline WidgetSystem variant for local ZV-1 firmware images."""
import argparse
import hashlib
import os
import struct
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "build/touch-native/widget201"
PROFILES = {
    "stock": ("49fd771830f5efc27d79ebef965eeadf68dad6fcae4b22710ed7b4af1350068d",
              "6df626f5ea17970ddd48aeca52eeb924d119b22b8ed491ee643c907b033a840e",
              "5b0152c3c936a26b2638023916bc739e2ec54804240296fe8f16af36d22cd11a"),
    "ftp": ("6610be120bee0ac521aab32b1bdd56bfab8e63430552045b67abbeea206dbb8c",
            "44e67a527157c44a71f89aa526cbe09f248e3437a7a4326e2ab2e79e627f6e96",
            "fb2d2d3836de3b76f74b86f76197506bc4a26cd0e8cb7a77b2d20355748fa3e7"),
}
NAMES = ("libObj.so", "viewUnified2.so", "CautionConfig.so")
CANDIDATES = {
    "stock": "204153a08a8b5ea28d670bcb95c44cc7ae2f8502d7fc6740384a03c708e6803d",
    "ftp": "84b0c9f5f0931cdbf90ad37d7dd0cee54ed1454ba48a66ff81dbda0a40ca5408",
}
HANDLERS = {0x13b08a8: ("widget_move", 0x62ad79),
            0x13b08b0: ("widget_press", 0x62acbd),
            0x13b08b8: ("widget_release", 0x62abb1)}
PH = 0x135fc50
# Dynamic symbol 2625, InputService::callback_tp. Keep the body intact.
INPUT = 0x3784 + 2625 * 16 + 4
FILE = 0x1460000
VA = 0x14a0000


def sha(data):
    return hashlib.sha256(data).hexdigest()


def compile_ui():
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run([sys.executable, "-B", HERE / "build.py"], check=True)
    prefix = os.environ.get("CROSS_COMPILE", "arm-linux-gnueabi-")

    def arm(tool, *args):
        return subprocess.check_output([prefix + tool, *args], cwd=OUT)

    arm("gcc", "-c", "-mthumb", "-mcpu=cortex-a5", "-mfpu=vfpv3-d16",
        "-mfloat-abi=softfp", "-Os", "-ffreestanding", "-fno-builtin",
        "-fomit-frame-pointer", "-fno-stack-protector", "-fpie", "-fvisibility=hidden",
        "-ffunction-sections", "-fdata-sections", "-Wall", "-Wextra", "-Werror",
        "-I", OUT.parent / "candidate", HERE / "widget201.c", "-o", "ui.o")
    arm("ld", "--gc-sections", "--build-id=none", "-T", HERE / "widget201.ld",
        "-o", "ui.elf", "ui.o")
    if arm("nm", "-u", "ui.elf").strip() or b"R_ARM_" in arm("readelf", "-r", "ui.elf"):
        raise ValueError("unresolved UI symbols")
    arm("objcopy", "-O", "binary", "-j", ".text", "ui.elf", "ui.bin")
    code = (OUT / "ui.bin").read_bytes()
    if not 0 < len(code) <= 0x8000 or any(x in code for x in
            (b"/tmp_bt", b"/log/", b"mlv2", b".mod", b"mt_log")):
        raise ValueError("unexpected UI build")
    symbols = {s[2]: int(s[0], 16) for s in
               (l.split() for l in arm("nm", "ui.elf").decode().splitlines()) if len(s) == 3}
    if symbols["widget_start"] != VA:
        raise ValueError("layout drift")
    return code, symbols


def build(original, profile, code, symbols):
    if sha(original) != PROFILES[profile][0]:
        raise ValueError("unrecognised ZV-1 UI library")
    image = bytearray(original)
    if any(image[PH:PH+192]) or len(image) > FILE:
        raise ValueError("no space for headers")
    # Preserve the original five headers, including ARM unwind and GNU_STACK.
    image[PH:PH+160] = original[52:212]
    struct.pack_into("<I", image, PH+32+16, PH+192)
    struct.pack_into("<I", image, PH+32+20, PH+192)
    struct.pack_into("<I", image, PH+64+20, 0x1499000-0x1360000)
    struct.pack_into("<8I", image, PH+160, 1, FILE, VA, VA, len(code), len(code), 5, 32768)
    struct.pack_into("<I", image, 28, PH)
    struct.pack_into("<H", image, 44, 6)
    image.extend(bytes(FILE-len(image)) + code)
    callback = symbols["mt_input"] | 1
    if not VA < callback < VA+len(code) or struct.unpack_from("<II", original, INPUT) != (0x3fae01, 388):
        raise ValueError("unexpected touch input symbol")
    struct.pack_into("<I", image, INPUT, callback)
    # Keep the firmware's R_ARM_RELATIVE entries and C++ this-adjustments.
    for off, (name, old) in HANDLERS.items():
        addr = symbols[name] | 1
        if not VA < addr < VA+len(code) or struct.unpack_from("<II", image, off) != (old, 0):
            raise ValueError(name)
        struct.pack_into("<I", image, off, addr)
    if revert(image, profile) != original:
        raise ValueError("UI rollback mismatch")
    return bytes(image)


def revert(image, profile):
    restored = bytearray(image[:21337808])
    struct.pack_into("<I", restored, 28, 52)
    struct.pack_into("<H", restored, 44, 5)
    restored[PH:PH+192] = bytes(192)
    struct.pack_into("<I", restored, INPUT, 0x3fae01)
    for off, (_, old) in HANDLERS.items():
        struct.pack_into("<I", restored, off, old)
    if sha(restored) != PROFILES[profile][0]:
        raise ValueError("unexpected changes outside widget build")
    return bytes(restored)


def verified_pair(profile):
    candidate = (OUT / f"libObj.{profile}.so").read_bytes()
    if sha(candidate) != CANDIDATES[profile]:
        raise ValueError("unverified image: " + profile)
    return revert(candidate, profile), candidate


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", choices=PROFILES)
    parser.add_argument("--lib-dir", type=Path, help="local directory with the three matching UI libraries")
    args = parser.parse_args()
    if bool(args.lib_dir) != bool(args.profile):
        parser.error("--profile and --lib-dir must be supplied together")
    code, symbols = compile_ui()
    print("ui.bin", len(code), sha(code))
    if args.profile:
        profile = args.profile
        blobs = [(args.lib_dir / name).read_bytes() for name in NAMES]
        if tuple(map(sha, blobs)) != PROFILES[profile]:
            raise ValueError("unknown or mixed library set")
        result = build(blobs[0], profile, code, symbols)
        if sha(result) != CANDIDATES[profile]:
            raise ValueError("unexpected output; check compiler and sources")
        path = OUT / f"libObj.{profile}.so"
        path.write_bytes(result)
        print(path, sha(result))


if __name__ == "__main__":
    main()
