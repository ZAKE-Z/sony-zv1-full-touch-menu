"""Replay LCD contacts through the ZV-1 and A7C QEMU guests' native I-TpMain queue."""
import argparse
import base64
import hashlib
import json
from pathlib import Path
import secrets
import socket
import time


class Camera:
    def __init__(self, path, model, run="1"):
        self.path = Path(path).resolve()
        prefix = f"zv1-init-{run}-" if model == "zv1" else ""
        self.serial = self.connect(prefix + "serial.sock")
        self.qmp = self.connect(prefix + "qmp.sock")
        self.stream = self.qmp.makefile("rb")
        assert "QMP" in json.loads(self.stream.readline())
        self.execute("qmp_capabilities")

    def connect(self, name):
        s = socket.socket(socket.AF_UNIX)
        s.settimeout(12)
        s.connect(str(self.path / name))
        return s

    def execute(self, command, **args):
        self.qmp.sendall(json.dumps(dict(execute=command, arguments=args)).encode() + b"\n")
        while True:
            msg = json.loads(self.stream.readline())
            if "event" not in msg:
                if "error" in msg:
                    raise RuntimeError(msg["error"])
                return msg["return"]

    def shell(self, cmd):
        marker = secrets.token_hex(5)
        self.serial.sendall(f"{cmd}; echo VM'{marker}'=$?\n".encode())
        out = bytearray()
        end = f"VM{marker}=".encode()
        while end not in out or b"\n" not in out.split(end, 1)[1]:
            part = self.serial.recv(65536)
            if not part:
                raise EOFError(cmd[:40])
            out.extend(part)
        result, status = out.split(end, 1)
        text = result.decode(errors="replace").replace("\r", "")
        if status.splitlines()[0].strip() != b"0":
            raise RuntimeError(text[-600:])
        return text

    def upload(self, src, dest):
        data = Path(src).read_bytes()
        encoded = base64.b64encode(data).decode()
        for i in range(0, len(encoded), 480):
            self.shell(f"echo '{encoded[i:i+480]}' | busybox base64 -d {'>>' if i else '>'}{dest}")
        if hashlib.sha256(data).hexdigest() not in self.shell(f"busybox sha256sum {dest}"):
            raise RuntimeError("guest readback mismatch: " + dest)

    def frame(self, name):
        from PIL import Image
        ppm = self.path / (name + ".ppm")
        self.execute("screendump", filename=str(ppm), device="vph", head=0)
        im = Image.open(ppm)
        im.save(ppm.with_suffix(".png"))
        return hashlib.sha256(im.tobytes()).hexdigest()[:16]

    def report(self, x, y, slot, down):
        # ZV-1 av-cam.bin 0x6371e3b4..0x6371e3c8: [sample:15, pressure:8, slot:4].
        xy = (round(x * 255 / 639) << 16) | round(y * 255 / 479)
        sample = int(time.monotonic() * 1000) & 0x7fff
        aux = (sample << 16) | (32 * down << 8) | slot
        self.shell(f"/usr/bin/sndcmd.elf 0x007b0026 d:0x01000000 d:{xy} d:{down} d:{aux}")

    def touch(self, points):
        if not points or len(points[0]) not in (2, 4):
            raise ValueError("expected x,y or x1,y1,x2,y2")
        if any(len(p) != len(points[0]) or any(not 0 <= v < (640, 480)[i % 2]
               for i, v in enumerate(p)) for p in points):
            raise ValueError("expected consistent 640x480 LCD coordinates")
        active = {}
        try:
            for p in points:
                for slot, xy in enumerate(zip(p[::2], p[1::2])):
                    active[slot] = xy
                    self.report(*xy, slot, 1)
                time.sleep(.09 if len(points) == 1 else .045)
        finally:
            for slot, xy in reversed(active.items()):
                self.report(*xy, slot, 0)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("model", choices=["a7c", "zv1"])
    parser.add_argument("points", nargs="*", help="x,y or x1,y1,x2,y2 per sample in LCD pixels")
    parser.add_argument("--dir", type=Path)
    parser.add_argument("--run", default="1")
    parser.add_argument("--frame")
    args = parser.parse_args()
    cam = Camera(args.dir or Path("build/vmtouch") / args.model, args.model, args.run)
    if args.points:
        cam.touch([tuple(map(int, pair.split(","))) for pair in args.points])
        time.sleep(.6)
    if args.frame:
        print(args.model, cam.frame(args.frame))
