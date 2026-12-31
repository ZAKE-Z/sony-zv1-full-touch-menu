"""ARM playback smoke test and optional local firmware checks."""
import io
import struct
import sys
import unittest
from pathlib import Path
from elftools.elf.elffile import ELFFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src/touch"))
import widget201 as w


class Widget201(unittest.TestCase):
    def test_widget_playback(self):
        """Run the shipped input export and widget callbacks on ARM."""
        from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_HOOK_CODE
        from unicorn.arm_const import (UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_R1,
                                       UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_SP,
                                       UC_ARM_REG_PC, UC_ARM_REG_FPEXC, UC_ARM_REG_C1_C0_2)
        u = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
        u.reg_write(UC_ARM_REG_C1_C0_2,0xf00000)
        u.reg_write(UC_ARM_REG_FPEXC,1<<30)
        obj, view, ram = 0x5000000, 0x13000000, 0x200000
        u.mem_map(obj, 0x1500000)
        u.mem_map(view, 0xc00000)
        u.mem_map(ram, 0x10000)
        u.mem_write(obj+w.VA, (w.OUT/"ui.bin").read_bytes())
        with (w.OUT/"ui.elf").open("rb") as f:
            sym = {s.name.split(".")[0]: obj+(s["st_value"] & ~1)
                   for s in ELFFile(f).get_section_by_name(".symtab").iter_symbols()}
        def words(addr,*values):
            u.mem_write(addr,struct.pack("<"+"I"*len(values),*values))
        def stub(addr, fn):
            u.mem_write(addr,b"\x70\x47")
            def invoke(cpu,*_):
                cpu.reg_write(UC_ARM_REG_R0,fn(cpu) or 0)
            u.hook_add(UC_HOOK_CODE,invoke,begin=addr,end=addr)
        def call(addr,a,b):
            u.reg_write(UC_ARM_REG_R0,a)
            u.reg_write(UC_ARM_REG_R1,b)
            u.reg_write(UC_ARM_REG_SP,ram+0x10000)
            u.reg_write(UC_ARM_REG_LR,ram|1)
            u.emu_start(addr|1,ram,count=30000)
            self.assertEqual(u.reg_read(UC_ARM_REG_PC),ram)
            return u.reg_read(UC_ARM_REG_R0)
        sys, msg, vm, entries, front = (ram+i*0x100 for i in range(1,6))
        keys, moves = [], []
        words(sym["zv1_view_base"],view)
        words(obj+0x1491af4,vm)
        words(vm,1)
        words(vm+32,entries)
        words(entries+4,front)
        words(front,view+0xb0d788)
        words(sym["native_state"],0x4d544632,3,2)
        stub(obj+0x3fae00,lambda cpu: 77)
        stub(obj+0x629b94,lambda cpu: sys)
        stub(obj+0x62ad78,lambda cpu: moves.append(1))
        for pos in (0x62acbc,0x62abb0,0x62b8b8,0x603682,0x4147e8):
            stub(obj+pos,lambda cpu: 0)
        def position(cpu):
            for reg in (UC_ARM_REG_R2,UC_ARM_REG_R3):
                cpu.mem_write(cpu.reg_read(reg),struct.pack("<h",200))
        stub(obj+0x629e7c,position)
        stub(sym["push_async_event"],lambda cpu: keys.append(cpu.reg_read(UC_ARM_REG_R0)))
        stub(sym["get_mono_ms"],lambda cpu: now)
        def contact(slot,x,status):
            words(ram+0x800,0x11013001,(x<<16)|210,status,0,0x2000|slot,0)
            addr = sym["mt_input"]
            self.assertEqual(call(addr,12,ram+0x800),77)
        def widget(action):
            call(sym["widget_"+action],sys,msg)
        now = 100
        contact(0,200,1)
        widget("press")
        widget("move")
        self.assertEqual(moves,[1])
        contact(1,400,1)
        contact(0,150,0x80000001)
        widget("move")
        self.assertEqual(keys,[0x15010202,0x15010201])
        now = 200
        words(front,view+0xb7a1b8)
        contact(1,310,0x80000001)
        widget("move")
        self.assertEqual(keys[-2:],[0x15010212,0x15010211])
        self.assertEqual(moves,[1])
        now = 300
        words(front,0)
        contact(1,430,0x80000001)
        widget("move")
        contact(1,430,0)
        contact(0,150,0)
        widget("release")
        self.assertEqual(len(keys),4)
        contact(0,100,1)
        widget("press")
        widget("move")
        self.assertEqual(moves,[1,1,1])

    def test_images(self):
        if not any((w.OUT/f"libObj.{p}.so").exists() for p in w.PROFILES):
            self.skipTest("no local firmware images built")
        for profile, hashes in w.PROFILES.items():
            if not (w.OUT/f"libObj.{profile}.so").exists():
                continue
            with self.subTest(profile=profile):
                original, data = w.verified_pair(profile)
                self.assertEqual(w.sha(original), hashes[0])
                # Only change the input export, never the original callback body.
                untouched = bytearray(data[:len(original)])
                for start, count in [(28, 4), (44, 2), (w.PH, 192), (w.INPUT, 4)] + [
                    (off, 4) for off in w.HANDLERS
                ]:
                    untouched[start:start+count] = original[start:start+count]
                self.assertTrue(untouched == original)
                self.assertEqual(data[w.FILE:], (w.OUT / "ui.bin").read_bytes())
                elf = ELFFile(io.BytesIO(data))
                loads = [s for s in elf.iter_segments() if s["p_type"] == "PT_LOAD"]
                self.assertEqual([s["p_flags"] for s in loads], [5, 6, 5])
                for left, right in zip(loads, loads[1:]):
                    self.assertLessEqual(left["p_vaddr"] + left["p_memsz"], right["p_vaddr"])
                self.assertEqual(loads[-1]["p_vaddr"], w.VA)
                self.assertEqual(loads[-1].data(), data[w.FILE:])
                sites = set()
                for off in w.HANDLERS:
                    entry, adjust = struct.unpack_from("<II", data, off)
                    self.assertEqual(adjust, 0)
                    self.assertEqual(entry & 1, 1)
                    self.assertTrue(0 <= entry - w.VA < len(data)-w.FILE)
                    sites.add(entry)
                self.assertEqual(len(sites), 3)
                cb = elf.get_section_by_name(".dynsym").get_symbol(2625)
                self.assertEqual(cb.name, "_ZN12InputService11callback_tpEiP16_InfraInputEvent")
                self.assertNotIn(cb["st_value"], sites)
                self.assertEqual(cb["st_value"] & 1, 1)
                self.assertTrue(w.VA < cb["st_value"] < w.VA+len(data)-w.FILE)

    def test_reject_unknown_input(self):
        with self.assertRaises(ValueError):
            w.build(b"unexpected", "stock", b"", {})
        if not (w.OUT/"libObj.stock.so").exists():
            return
        _, modified = w.verified_pair("stock")
        with self.assertRaises(ValueError):
            w.revert(modified, "ftp")
        damaged = bytearray(modified)
        damaged[0x3fae00] ^= 1
        with self.assertRaises(ValueError):
            w.revert(damaged, "stock")
