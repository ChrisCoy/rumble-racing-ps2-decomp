"""Find hoisted busy-waits in the GCC objects: branches whose target is themselves (b . / beq x,y,.)
or tight loops that contain no load. Usage: python work/_selfloop_scan.py [objdir]"""
import sys, glob, os, capstone
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

d = sys.argv[1] if len(sys.argv) > 1 else "work/obj"
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS64 | capstone.CS_MODE_LITTLE_ENDIAN)
md.detail = False
BR = {"b", "beq", "bne", "beqz", "bnez", "bgez", "bltz", "bgtz", "blez", "bc1t", "bc1f", "beql", "bnel", "bc1tl", "bc1fl"}
LOADS = ("lw", "lb", "lbu", "lh", "lhu", "ld", "lq", "lwc1", "lqc2", "lwu", "ll", "lwl", "lwr", "ldl", "ldr")
CALLS = ("jal", "jalr", "syscall")
hits = []
for p in sorted(glob.glob(os.path.join(d, "*.o"))):
    try:
        e = ELFFile(open(p, "rb"))
    except Exception:
        continue
    for sec in e.iter_sections():
        if not sec.name.startswith(".text") or sec["sh_size"] == 0:
            continue
        data = sec.data()
        ins = list(md.disasm(data, 0))
        for k, i in enumerate(ins):
            if i.mnemonic not in BR:
                continue
            ops = i.op_str.split(", ")
            try:
                tgt = int(ops[-1], 16) if ops[-1].startswith("0x") else int(ops[-1])
            except ValueError:
                continue
            if tgt > i.address:
                continue
            body = [x for x in ins if tgt <= x.address <= i.address + 4]
            if not body:
                continue
            if any(x.mnemonic.startswith(CALLS) for x in body):
                continue
            has_load = any(x.mnemonic in LOADS for x in body)
            if tgt == i.address or not has_load:
                # a loop with no load and no call can only end by register state -> suspicious if it has no store/arith progress
                n = len(body)
                if tgt == i.address or n <= 16:
                    hits.append((os.path.basename(p)[:-2], sec.name, i.address, n, " ; ".join(f"{x.mnemonic} {x.op_str}" for x in body)))
for h in hits:
    print(f"{h[0]} {h[1]} +0x{h[2]:X} n={h[3]}: {h[4]}")
print(len(hits), "suspicious loops in", len({h[0] for h in hits}), "objects")
