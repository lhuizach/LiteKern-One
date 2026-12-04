# Milestone 1 plan: adders

Step 1 (now): half adder. Adds two 1-bit numbers a and b.
  sum   = a XOR b   (1 when exactly one input is 1)
  carry = a AND b   (1 only when both are 1)
Test: try all 4 input combinations (truth table) and compare with the expected result.
Step 2 (later, after approval): full adder (adds a carry-in), then 32-bit adder.

## Step 2 plan: full adder
Adds a, b and a carry-in (cin). Built from two half adders and an OR gate:
  half adder 1: a + b           -> s1, c1
  half adder 2: s1 + cin        -> sum, c2
  cout = c1 OR c2
Test: all 8 combinations of (a, b, cin), compared with Verilog's own a+b+cin.
Then check the test can fail by breaking a copy of the design.

## Step 3 plan: 32-bit adder
Chain 32 full adders. Bit 0 gets cin from outside; each cout feeds the next bit's cin;
the last cout is the carry-out of the whole number. Result wraps around if it does not fit in 32 bits.
Test: edge cases (0+0, all ones, overflow wrap, carry rippling through all 32 bits,
single-bit cases for each position, cin on/off) plus 10,000 random pairs, all checked
against Verilog's own {cout,sum} = a + b + cin. Then break a copy to prove the test can fail.

# Milestone 2, step 1: ALU
ALU = the CPU part that does the maths. Inputs a, b (32 bits) and op (4 bits, same as RISC-V: {funct7[5], funct3}).
| op   | name | how |
|------|------|-----|
| 0000 | ADD  | a + b using adder32 |
| 1000 | SUB  | a + (NOT b) + 1 using the same adder32 (two's complement trick) |
| 0001 | SLL  | shift left by b[4:0] |
| 0010 | SLT  | 1 if a < b as signed numbers: if signs differ, a is smaller when a is negative; else look at the sign of a-b |
| 0011 | SLTU | 1 if a < b unsigned: a-b needs a borrow, i.e. the adder's carry-out is 0 |
| 0100 | XOR  | bitwise |
| 0101 | SRL  | shift right, fill with 0 |
| 1101 | SRA  | shift right, fill with the sign bit |
| 0110 | OR   | bitwise |
| 0111 | AND  | bitwise |
Anything else gives 0.
Shifts: built from 5 stages (shift by 1, 2, 4, 8, 16), each switched on or off by one bit of the shift amount ("barrel shifter").
Shift left = reverse the bits, shift right, reverse again.
Test: all edge value pairs x all ops, all 32 shift amounts, 20,000 random per op, checked against Verilog's own operators.

# Milestone 2, step 2: register file
32 storage slots (x0..x31) of 32 bits each. A small, fast memory inside the CPU.
- Two read ports (raddr1/rdata1, raddr2/rdata2): read two registers at once, no clock needed (instant).
- One write port (we, waddr, wdata): writes on the rising clock edge, only when we = 1.
- x0 is special in RISC-V: always reads 0, writes to it are thrown away.
- If you read a register on the same cycle it is written, you get the OLD value (the new one appears next cycle). The single-cycle KernCore will work with that.
- Registers start at 0 (initial block). On the FPGA that becomes the power-up value.
Test: model of 32 numbers in the testbench; check both read ports against it every cycle with edge cases + 50,000 random cycles.

# Milestone 2, step 3: instruction decoder
Input: one 32-bit RISC-V instruction. Output: which registers (rs1, rs2, rd), the constant (imm, rebuilt from scattered bits
and sign-extended), the ALU op, and control switches (reg_write, mem_read, mem_write, branch, jal, jalr, alu_a_pc, alu_b_imm, wb_sel).
Anything that is not a valid RV32I instruction sets `illegal` and turns every control switch off (safe NOP).
ECALL/EBREAK/CSR are not part of this core yet, so they count as illegal. FENCE is a NOP.
Test: a Python script encodes thousands of valid instructions (all 37 RV32I forms, random fields + extreme constants)
plus random and bit-flipped words (illegal ones), computes the expected decode with an independent Python model
(the encoder is cross-checked against the real RISC-V assembler), and the Verilog testbench compares every field.

# Milestone 2, step 4: KernCore (single-cycle RV32I)
One instruction per clock tick, all in one go: fetch -> decode -> read registers -> ALU -> memory -> write back -> next pc.
Pieces already built and tested: decoder, register file, ALU (2 copies: one for the result, one to compare for branches), adder32 (pc+4 and pc+imm).
Memory interface (the testbench / later the FPGA provides it):
  imem_addr -> imem_data               instruction fetch (reads at once, no clock)
  dmem_addr, dmem_wdata, dmem_wstrb, dmem_we -> dmem_rdata   data access, 32-bit words; 4 "byte strobes" say which bytes a store changes.
The core itself picks the right byte/half out of a loaded word (sign or zero extending) and moves stored bytes into place.
Not included on purpose: misaligned accesses (assumed aligned), interrupts, CSRs, ECALL/EBREAK (illegal flag only).
Next pc: jal and taken branches = pc + imm; jalr = (rs1 + imm) with bit 0 cleared; otherwise pc + 4.
Test (milestone 3): the official riscv-tests "rv32ui" suite, run in simulation, with a custom no-CSR test environment.
