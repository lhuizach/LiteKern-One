"""Write build/decoder_vectors.mem: 5 words per vector (instr, imm, ctrl, regs, kind). First word = vector count."""
import random, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rvmodel as m
out = sys.argv[1]
rng = random.Random(2026)
words = []
for _ in range(1500):                        # random valid instances of every form
    for name, w in m.legal_forms(rng): words.append(w)
for w in list(words)[:6000]:                 # near misses: flip one bit of a valid word
    words.append(w ^ (1 << rng.randrange(32)))
for _ in range(20000): words.append(rng.getrandbits(32))      # fully random
for op in range(128):                        # every opcode with every funct3 and both funct7 patterns that matter
    for f3 in range(8):
        for f7 in (0, 0x20, 0x01, 0x7F):
            words.append((f7 << 25) | (3 << 20) | (1 << 15) | (f3 << 12) | (2 << 7) | op)
for w in (0x00000013, 0x00000000, 0xFFFFFFFF, 0x00000073, 0x00100073, 0x0000100F, 0x0FF0000F):   # nop, zeros, ones, ecall, ebreak, fence.i, fence
    words.append(w)
lines = [f"{len(words):08x}"]
nlegal = 0
for w in words:
    d = m.decode(w)
    nlegal += 1 - d['illegal']
    ctrl = (d['illegal'] | d['reg_write'] << 1 | d['mem_read'] << 2 | d['mem_write'] << 3 | d['branch'] << 4 | d['jal'] << 5 |
            d['jalr'] << 6 | d['alu_a_pc'] << 7 | d['alu_b_imm'] << 8 | d['wb_sel'] << 9 | d['alu_op'] << 11 | d['funct3'] << 15)
    regs = d['rd'] | d['rs1'] << 5 | d['rs2'] << 10
    lines += [f"{w:08x}", f"{d['imm']:08x}", f"{ctrl:08x}", f"{regs:08x}"]
os.makedirs(os.path.dirname(out), exist_ok=True)
open(out, "w").write("\n".join(lines) + "\n")
print(f"wrote {len(words)} vectors ({nlegal} legal, {len(words) - nlegal} illegal) to {out}")
