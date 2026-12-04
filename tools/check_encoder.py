"""Cross-check rvmodel's encoder against the real RISC-V assembler. Usage: check_encoder.py"""
import random, subprocess, tempfile, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rvmodel as m
rng = random.Random(1)
lines, words = [], []
def add(text, word): lines.append(text); words.append(word)
for _ in range(40):
    r = lambda: rng.randrange(32)
    for n, (f7, f3) in m.R_OPS.items():
        a, b, c = r(), r(), r(); add(f"{n} x{a}, x{b}, x{c}", m.enc_R(f7, c, b, f3, a, m.OP_REG))
    for n, f3 in m.I_OPS.items():
        a, b, i = r(), r(), rng.randrange(-2048, 2048); add(f"{n} x{a}, x{b}, {i}", m.enc_I(i, b, f3, a, m.OP_IMM))
    for n, (f7, f3) in m.SH_OPS.items():
        a, b, s = r(), r(), rng.randrange(32); add(f"{n} x{a}, x{b}, {s}", m.enc_R(f7, s, b, f3, a, m.OP_IMM))
    for n, f3 in m.LD_OPS.items():
        a, b, i = r(), r(), rng.randrange(-2048, 2048); add(f"{n} x{a}, {i}(x{b})", m.enc_I(i, b, f3, a, m.OP_LD))
    for n, f3 in m.ST_OPS.items():
        a, b, i = r(), r(), rng.randrange(-2048, 2048); add(f"{n} x{a}, {i}(x{b})", m.enc_S(i, a, b, f3, m.OP_ST))
    for n, f3 in m.BR_OPS.items():
        a, b, i = r(), r(), rng.randrange(-2048, 2048) * 2; add(f"{n} x{a}, x{b}, .+{i}", m.enc_B(i, b, a, f3, m.OP_BR))
    a, i = r(), rng.randrange(1 << 20); add(f"lui x{a}, {i}", m.enc_U(i, a, m.OP_LUI)); add(f"auipc x{a}, {i}", m.enc_U(i, a, m.OP_AUIPC))
    a, i = r(), rng.randrange(-(1 << 19), 1 << 19) * 2; add(f"jal x{a}, .+{i}", m.enc_J(i, a, m.OP_JAL))
    a, b, i = r(), r(), rng.randrange(-2048, 2048); add(f"jalr x{a}, {i}(x{b})", m.enc_I(i, b, 0, a, m.OP_JALR))
with tempfile.TemporaryDirectory() as d:
    s = os.path.join(d, "t.s"); o = os.path.join(d, "t.o"); b = os.path.join(d, "t.bin")
    open(s, "w").write(".option norelax\n.text\n" + "\n".join(lines) + "\n")
    subprocess.check_call(["riscv64-unknown-elf-gcc", "-march=rv32i", "-mabi=ilp32", "-c", s, "-o", o])
    subprocess.check_call(["riscv64-unknown-elf-objcopy", "-O", "binary", "-j", ".text", o, b])
    data = open(b, "rb").read()
got = [int.from_bytes(data[i:i + 4], "little") for i in range(0, len(data), 4)]
bad = [(l, hex(w), hex(g)) for l, w, g in zip(lines, words, got) if w != g]
print(f"encoder cross-check: {len(words)} instructions assembled by the real assembler, {len(bad)} mismatches")
for x in bad[:10]: print("  MISMATCH", x)
ok = not bad and len(got) == len(words)
print("PASS" if ok else "FAILED")
sys.exit(0 if ok else 1)
