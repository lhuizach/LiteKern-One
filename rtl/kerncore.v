// KernCore: single-cycle RV32I CPU.
// Memory is outside the core: instruction port (combinational read) and data port (32-bit words with byte strobes).
// Misaligned loads/stores are not supported. ECALL/EBREAK/CSR are not implemented (they raise illegal_instr and act as NOPs).
module kerncore #(
    parameter RESET_PC = 32'h0000_0000
) (
    input  wire        clk,
    input  wire        rst,           // synchronous, active high
    // instruction memory
    output wire [31:0] imem_addr,
    input  wire [31:0] imem_data,
    // data memory
    output wire [31:0] dmem_addr,
    output wire [31:0] dmem_wdata,
    output wire [3:0]  dmem_wstrb,
    output wire        dmem_we,
    output wire        dmem_re,
    input  wire [31:0] dmem_rdata,
    // debug
    output wire        illegal_instr
);
    // ---------------- program counter ----------------
    reg  [31:0] pc;
    assign imem_addr = pc;
    wire [31:0] instr = imem_data;

    // ---------------- decode ----------------
    wire [4:0]  rs1, rs2, rd;
    wire [2:0]  funct3;
    wire [31:0] imm;
    wire [3:0]  alu_op;
    wire        reg_write, mem_read, mem_write, branch, jal, jalr, alu_a_pc, alu_b_imm, illegal;
    wire [1:0]  wb_sel;
    decoder dec (.instr(instr), .rs1(rs1), .rs2(rs2), .rd(rd), .funct3(funct3), .imm(imm), .alu_op(alu_op),
                 .reg_write(reg_write), .mem_read(mem_read), .mem_write(mem_write), .branch(branch),
                 .jal(jal), .jalr(jalr), .alu_a_pc(alu_a_pc), .alu_b_imm(alu_b_imm), .wb_sel(wb_sel), .illegal(illegal));
    assign illegal_instr = illegal;

    // ---------------- registers ----------------
    wire [31:0] rdata1, rdata2;
    reg  [31:0] wb_data;
    regfile rf (.clk(clk), .we(reg_write & ~rst), .waddr(rd), .wdata(wb_data),
                .raddr1(rs1), .raddr2(rs2), .rdata1(rdata1), .rdata2(rdata2));

    // ---------------- ALU ----------------
    wire [31:0] alu_a = alu_a_pc  ? pc  : rdata1;
    wire [31:0] alu_b = alu_b_imm ? imm : rdata2;
    wire [31:0] alu_result;
    alu main_alu (.a(alu_a), .b(alu_b), .op(alu_op), .result(alu_result));

    // ---------------- branch compare (second ALU) ----------------
    // beq/bne: subtract and look for zero. blt/bge: SLT. bltu/bgeu: SLTU.
    reg  [3:0]  cmp_op;
    always @* begin
        case (funct3[2:1])
            2'b00:   cmp_op = 4'b1000;   // SUB
            2'b10:   cmp_op = 4'b0010;   // SLT
            default: cmp_op = 4'b0011;   // SLTU
        endcase
    end
    wire [31:0] cmp_result;
    alu cmp_alu (.a(rdata1), .b(rdata2), .op(cmp_op), .result(cmp_result));
    wire cmp_true = (funct3[2:1] == 2'b00) ? (cmp_result == 32'b0) : cmp_result[0];
    wire take_branch = branch & (cmp_true ^ funct3[0]);   // funct3[0] = 1 means the "not" form (bne, bge, bgeu)

    // ---------------- next pc ----------------
    wire [31:0] pc_plus4, pc_plus_imm;
    wire        unused_c1, unused_c2;
    adder32 add4   (.a(pc), .b(32'd4), .cin(1'b0), .sum(pc_plus4),    .cout(unused_c1));
    adder32 addimm (.a(pc), .b(imm),   .cin(1'b0), .sum(pc_plus_imm), .cout(unused_c2));
    wire [31:0] next_pc = jalr                 ? {alu_result[31:1], 1'b0} :
                          (jal | take_branch)  ? pc_plus_imm :
                                                 pc_plus4;
    always @(posedge clk)
        if (rst) pc <= RESET_PC;
        else     pc <= next_pc;

    // ---------------- data memory ----------------
    assign dmem_addr = alu_result;
    assign dmem_re   = mem_read & ~rst;
    assign dmem_we   = mem_write & ~rst;
    wire [1:0] byte_off = alu_result[1:0];

    // stores: move the data into the right byte lanes and set the strobes
    reg [3:0]  strobe;
    reg [31:0] store_data;
    always @* begin
        case (funct3[1:0])
            2'b00:   begin store_data = {4{rdata2[7:0]}};  strobe = 4'b0001 << byte_off; end   // sb
            2'b01:   begin store_data = {2{rdata2[15:0]}}; strobe = 4'b0011 << byte_off; end   // sh
            default: begin store_data = rdata2;            strobe = 4'b1111;             end   // sw
        endcase
    end
    assign dmem_wdata = store_data;
    assign dmem_wstrb = mem_write ? strobe : 4'b0000;

    // loads: pick the byte / halfword out of the word, then sign- or zero-extend
    wire [31:0] shifted = dmem_rdata >> {byte_off, 3'b000};
    reg  [31:0] load_data;
    always @* begin
        case (funct3)
            3'b000:  load_data = {{24{shifted[7]}},  shifted[7:0]};    // lb
            3'b001:  load_data = {{16{shifted[15]}}, shifted[15:0]};   // lh
            3'b100:  load_data = {24'b0, shifted[7:0]};                // lbu
            3'b101:  load_data = {16'b0, shifted[15:0]};               // lhu
            default: load_data = dmem_rdata;                           // lw
        endcase
    end

    // ---------------- write back ----------------
    always @* begin
        case (wb_sel)
            2'd0:    wb_data = alu_result;
            2'd1:    wb_data = load_data;
            2'd2:    wb_data = pc_plus4;
            default: wb_data = imm;
        endcase
    end
endmodule
