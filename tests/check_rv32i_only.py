#!/usr/bin/env python3
"""Check that a program uses ONLY base RV32I instructions (so KernCore can run it): disassemble and look at every mnemonic.
Usage: check_rv32i_only.py file.elf"""
import subprocess, sys, re
ALLOWED = set("""lui auipc jal jalr beq bne blt bge bltu bgeu lb lh lw lbu lhu sb sh sw addi slti sltiu xori ori andi slli srli srai
add sub sll slt sltu xor srl sra or and fence""".split())
out = subprocess.check_output(["riscv64-unknown-elf-objdump", "-d", "-M", "no-aliases", sys.argv[1]], text=True)
count, bad = {}, {}
for line in out.splitlines():
    m = re.match(r"\s*[0-9a-f]+:\s+[0-9a-f]+\s+(\S+)", line)
    if not m: continue
    mn = m.group(1); count[mn] = count.get(mn, 0) + 1
    if mn not in ALLOWED: bad[mn] = bad.get(mn, 0) + 1
total = sum(count.values())
print(f"{total} instructions, {len(count)} different kinds, {len(bad)} outside RV32I base" + (": " + ", ".join(sorted(bad)) if bad else ""))
ok = not bad and total > 0        # zero instructions found would mean the check itself is broken
print("PASS" if ok else "FAILED")
sys.exit(0 if ok else 1)
