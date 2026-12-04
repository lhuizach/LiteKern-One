`timescale 1ns/1ps
// Reads build/decoder_vectors.mem (made by tools/gen_decoder_vectors.py): count, then 4 words per vector.
module decoder_tb;
    reg  [31:0] instr;
    wire [4:0]  rs1, rs2, rd;
    wire [2:0]  funct3;
    wire [31:0] imm;
    wire [3:0]  alu_op;
    wire reg_write, mem_read, mem_write, branch, jal, jalr, alu_a_pc, alu_b_imm, illegal;
    wire [1:0] wb_sel;

    decoder dut (.instr(instr), .rs1(rs1), .rs2(rs2), .rd(rd), .funct3(funct3), .imm(imm), .alu_op(alu_op),
                 .reg_write(reg_write), .mem_read(mem_read), .mem_write(mem_write), .branch(branch),
                 .jal(jal), .jalr(jalr), .alu_a_pc(alu_a_pc), .alu_b_imm(alu_b_imm), .wb_sel(wb_sel), .illegal(illegal));

    reg [31:0] mem [0:499999];
    integer n, i, errors, legal_seen, illegal_seen;
    reg [31:0] e_imm, e_ctrl, e_regs;
    wire [31:0] g_ctrl = {17'b0, funct3, alu_op, wb_sel, alu_b_imm, alu_a_pc, jalr, jal, branch, mem_write, mem_read, reg_write, illegal};
    wire [31:0] g_regs = {17'b0, rs2, rs1, rd};

    initial begin
        $readmemh("build/decoder_vectors.mem", mem);
        n = mem[0]; errors = 0; legal_seen = 0; illegal_seen = 0;
        for (i = 0; i < n; i = i + 1) begin
            instr = mem[1 + 4*i]; e_imm = mem[2 + 4*i]; e_ctrl = mem[3 + 4*i]; e_regs = mem[4 + 4*i];
            #1;
            if (e_ctrl[0]) begin                       // expected illegal: only illegal flag + all-off controls matter
                illegal_seen = illegal_seen + 1;
                if (!illegal || imm !== 0 || alu_op !== 0 || reg_write || mem_read || mem_write || branch || jal || jalr ||
                    alu_a_pc || alu_b_imm || wb_sel !== 0) begin
                    errors = errors + 1;
                    if (errors <= 10) $display("FAIL illegal word %h not handled (illegal=%b reg_write=%b mem_write=%b branch=%b)", instr, illegal, reg_write, mem_write, branch);
                end
            end else begin
                legal_seen = legal_seen + 1;
                if (imm !== e_imm || g_ctrl !== e_ctrl || g_regs !== e_regs) begin
                    errors = errors + 1;
                    if (errors <= 10) $display("FAIL word %h: imm %h/%h ctrl %h/%h regs %h/%h (got/expected)", instr, imm, e_imm, g_ctrl, e_ctrl, g_regs, e_regs);
                end
            end
        end
        $display("vectors: %0d (%0d legal, %0d illegal), errors: %0d", n, legal_seen, illegal_seen, errors);
        if (errors == 0) $display("PASS"); else $display("FAILED");
        $finish;
    end
endmodule
