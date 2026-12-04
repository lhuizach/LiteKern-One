"""Independent Python model of RV32I encoding/decoding, used to test the Verilog decoder.
Written from the RISC-V spec, not from the Verilog."""
M32 = 0xFFFFFFFF

def sext(v, bits):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v >> (bits - 1) else v

def enc_R(f7, rs2, rs1, f3, rd, op): return (f7 << 25) | (rs2 << 20) | (rs1 << 15) | (f3 << 12) | (rd << 7) | op
def enc_I(imm, rs1, f3, rd, op):     return ((imm & 0xFFF) << 20) | (rs1 << 15) | (f3 << 12) | (rd << 7) | op
def enc_S(imm, rs2, rs1, f3, op):    return (((imm >> 5) & 0x7F) << 25) | (rs2 << 20) | (rs1 << 15) | (f3 << 12) | ((imm & 0x1F) << 7) | op
def enc_B(imm, rs2, rs1, f3, op):
    return (((imm >> 12) & 1) << 31) | (((imm >> 5) & 0x3F) << 25) | (rs2 << 20) | (rs1 << 15) | (f3 << 12) | (((imm >> 1) & 0xF) << 8) | (((imm >> 11) & 1) << 7) | op
def enc_U(imm20, rd, op):            return ((imm20 & 0xFFFFF) << 12) | (rd << 7) | op
def enc_J(imm, rd, op):
    return (((imm >> 20) & 1) << 31) | (((imm >> 1) & 0x3FF) << 21) | (((imm >> 11) & 1) << 20) | (((imm >> 12) & 0xFF) << 12) | (rd << 7) | op

OP_LUI, OP_AUIPC, OP_JAL, OP_JALR, OP_BR, OP_LD, OP_ST, OP_IMM, OP_REG, OP_FENCE, OP_SYS = 0x37, 0x17, 0x6F, 0x67, 0x63, 0x03, 0x23, 0x13, 0x33, 0x0F, 0x73

R_OPS = {'add': (0, 0), 'sub': (0x20, 0), 'sll': (0, 1), 'slt': (0, 2), 'sltu': (0, 3), 'xor': (0, 4),
         'srl': (0, 5), 'sra': (0x20, 5), 'or': (0, 6), 'and': (0, 7)}
I_OPS = {'addi': 0, 'slti': 2, 'sltiu': 3, 'xori': 4, 'ori': 6, 'andi': 7}
SH_OPS = {'slli': (0, 1), 'srli': (0, 5), 'srai': (0x20, 5)}
LD_OPS = {'lb': 0, 'lh': 1, 'lw': 2, 'lbu': 4, 'lhu': 5}
ST_OPS = {'sb': 0, 'sh': 1, 'sw': 2}
BR_OPS = {'beq': 0, 'bne': 1, 'blt': 4, 'bge': 5, 'bltu': 6, 'bgeu': 7}

def decode(w):
    """Return dict of expected decoder outputs for 32-bit word w."""
    op = w & 0x7F; rd = (w >> 7) & 31; f3 = (w >> 12) & 7; rs1 = (w >> 15) & 31; rs2 = (w >> 20) & 31; f7 = w >> 25
    d = dict(illegal=0, rd=rd, rs1=rs1, rs2=rs2, funct3=f3, imm=0, alu_op=0, reg_write=0, mem_read=0, mem_write=0,
             branch=0, jal=0, jalr=0, alu_a_pc=0, alu_b_imm=0, wb_sel=0)
    imm_i = sext(w >> 20, 12) & M32
    ok = True
    if op == OP_LUI:
        d.update(reg_write=1, wb_sel=3, imm=w & 0xFFFFF000)
    elif op == OP_AUIPC:
        d.update(reg_write=1, alu_a_pc=1, alu_b_imm=1, imm=w & 0xFFFFF000)
    elif op == OP_JAL:
        imm = (((w >> 31) & 1) << 20) | (((w >> 12) & 0xFF) << 12) | (((w >> 20) & 1) << 11) | (((w >> 21) & 0x3FF) << 1)
        d.update(reg_write=1, jal=1, wb_sel=2, imm=sext(imm, 21) & M32)
    elif op == OP_JALR and f3 == 0:
        d.update(reg_write=1, jalr=1, wb_sel=2, alu_b_imm=1, imm=imm_i)
    elif op == OP_BR and f3 in (0, 1, 4, 5, 6, 7):
        imm = (((w >> 31) & 1) << 12) | (((w >> 7) & 1) << 11) | (((w >> 25) & 0x3F) << 5) | (((w >> 8) & 0xF) << 1)
        d.update(branch=1, imm=sext(imm, 13) & M32)
    elif op == OP_LD and f3 in (0, 1, 2, 4, 5):
        d.update(reg_write=1, mem_read=1, wb_sel=1, alu_b_imm=1, imm=imm_i)
    elif op == OP_ST and f3 in (0, 1, 2):
        imm = (f7 << 5) | rd
        d.update(mem_write=1, alu_b_imm=1, imm=sext(imm, 12) & M32)
    elif op == OP_IMM:
        if f3 in (0, 2, 3, 4, 6, 7):
            d.update(reg_write=1, alu_b_imm=1, imm=imm_i, alu_op=f3)
        elif f3 == 1 and f7 == 0:
            d.update(reg_write=1, alu_b_imm=1, imm=imm_i, alu_op=1)
        elif f3 == 5 and f7 in (0, 0x20):
            d.update(reg_write=1, alu_b_imm=1, imm=imm_i, alu_op=(8 if f7 else 0) | 5)
        else: ok = False
    elif op == OP_REG:
        if f7 == 0 or (f7 == 0x20 and f3 in (0, 5)):
            d.update(reg_write=1, alu_op=((8 if f7 else 0) | f3))
        else: ok = False
    elif op == OP_FENCE and f3 == 0:
        pass
    else:
        ok = False
    if not ok or (op not in (OP_LUI, OP_AUIPC, OP_JAL, OP_JALR, OP_BR, OP_LD, OP_ST, OP_IMM, OP_REG, OP_FENCE)):
        d.update(illegal=1)
    if d['illegal']:
        d.update(imm=0, alu_op=0, reg_write=0, mem_read=0, mem_write=0, branch=0, jal=0, jalr=0, alu_a_pc=0, alu_b_imm=0, wb_sel=0)
    return d

def legal_forms(rng):
    """Yield (name, word, intended-fields) for one random instance of every RV32I instruction."""
    R = lambda: rng.randrange(32)
    def imm12(): return rng.choice([0, 1, -1, 2047, -2048, rng.randrange(-2048, 2048)])
    for n, (f7, f3) in R_OPS.items(): yield n, enc_R(f7, R(), R(), f3, R(), OP_REG)
    for n, f3 in I_OPS.items(): yield n, enc_I(imm12(), R(), f3, R(), OP_IMM)
    for n, (f7, f3) in SH_OPS.items(): yield n, enc_R(f7, rng.randrange(32), R(), f3, R(), OP_IMM)
    for n, f3 in LD_OPS.items(): yield n, enc_I(imm12(), R(), f3, R(), OP_LD)
    for n, f3 in ST_OPS.items(): yield n, enc_S(imm12(), R(), R(), f3, OP_ST)
    for n, f3 in BR_OPS.items():
        yield n, enc_B(rng.choice([0, 2, -2, 4094, -4096, rng.randrange(-2048, 2048) * 2]), R(), R(), f3, OP_BR)
    yield 'lui', enc_U(rng.choice([0, 1, 0xFFFFF, 0x80000, rng.randrange(1 << 20)]), R(), OP_LUI)
    yield 'auipc', enc_U(rng.choice([0, 1, 0xFFFFF, 0x80000, rng.randrange(1 << 20)]), R(), OP_AUIPC)
    yield 'jal', enc_J(rng.choice([0, 2, -2, 0xFFFFE, -0x100000, rng.randrange(-(1 << 19), 1 << 19) * 2]), R(), OP_JAL)
    yield 'jalr', enc_I(imm12(), R(), 0, R(), OP_JALR)
    yield 'fence', enc_I(0x0FF, 0, 0, 0, OP_FENCE)
