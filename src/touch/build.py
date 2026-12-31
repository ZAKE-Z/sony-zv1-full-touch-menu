"""Build an ARM DSO directly from the UI source, without the SMOD packer."""
import hashlib
import os
from pathlib import Path
import re
import subprocess

here = Path(__file__).resolve().parent
root = here.parents[1]
out = root / "build/touch-native/candidate"
out.mkdir(parents=True, exist_ok=True)
tool = os.environ.get("CROSS_COMPILE", "arm-linux-gnueabi-")
src = (here.parent / "mods/menu_touch_full/menu_touch_full.c").read_text()
regions = [(0x05d00000, 0x07199000, "obj"), (0x155e6000, 0x16376000, "view"),
           (0x17000000, 0x180cc000, "caution")]

def rebase(m):
    value = int(m[2], 16)
    for start, end, name in regions:
        if start <= value < end:
            return f"{m[1]}(zv1_{name}_base + {value-start:#x}u)"
    return m[0]

ui = re.sub(r"^(#define MT_\w+[ \t]+)(0x[0-9a-fA-F]+)u\b", rebase, src, flags=re.M)
(out / "touch_ui.inc").write_text(ui)
lib = out / "libzv1touch.so"
subprocess.run([tool+"gcc", "-mthumb", "-mcpu=cortex-a5", "-mfpu=vfpv3-d16",
    "-mfloat-abi=softfp", "-Os", "-ffreestanding", "-fno-builtin", "-fomit-frame-pointer",
    "-fno-stack-protector", "-fPIC", "-fvisibility=hidden", "-Wall", "-Wextra", "-Werror",
    "-nostdlib", "-shared", "-Wl,--no-undefined,-z,relro,-z,now,-z,noexecstack",
    "-Wl,-soname,libzv1touch.so", "-I", str(out), str(here/"native.c"), "-o", str(lib)], check=True)
data = lib.read_bytes()
assert not any(s in data for s in [b".mod", b"mlv2", b"mt_sc3", b"mt_log", b"/log/", b"/tmp_bt"])
manifest = f"{hashlib.sha256(data).hexdigest()}  {lib.name}\n"
(out/"MANIFEST.sha256").write_text(manifest)
print(len(data), manifest)
