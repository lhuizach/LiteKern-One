// RV32I instruction decoder (purely combinational).
// Illegal / unsupported instructions set `illegal` and turn every control switch off (acts like a NOP).
module decoder (
    input  wire [31:0] instr,
    output wire [4:0]  rs1,
    output wire [4:0]  rs2,
    output wire [4:0]  rd,
    output wire [2:0]  funct3,
    output reg  [31:0] imm,
    output reg  [3:0]  alu_op,      // {funct7[5], funct3}, same codes as the ALU
    output reg         reg_write,   // write rd?
    output reg         mem_read,    // load
    output reg         mem_write,   // store
    output reg         branch,
    output reg         jal,
    output reg         jalr,
    output reg         alu_a_pc,    // ALU input A: 0 = rs1, 1 = pc
    output reg         alu_b_imm,   // ALU input B: 0 = rs2, 1 = imm
    output reg  [1:0]  wb_sel,      // value written to rd: 0 ALU, 1 memory, 2 pc+4, 3 imm (LUI)
    output reg         illegal
);
    localparam OP_LUI = 7'b0110111, OP_AUIPC = 7'b0010111, OP_JAL = 7'b1101111, OP_JALR = 7'b1100111,
               OP_BR  = 7'b1100011, OP_LD    = 7'b0000011, OP_ST  = 7'b0100011, OP_IMM  = 7'b0010011,
               OP_REG = 7'b0110011, OP_FENCE = 7'b0001111;

    wire [6:0] opcode = instr[6:0];
    wire [6:0] funct7 = instr[31:25];
    assign rd     = instr[11:7];
    assign funct3 = instr[14:12];
    assign rs1    = instr[19:15];
    assign rs2    = instr[24:20];

    wire [31:0] imm_i = {{20{instr[31]}}, instr[31:20]};
    wire [31:0] imm_s = {{20{instr[31]}}, instr[31:25], instr[11:7]};
    wire [31:0] imm_b = {{19{instr[31]}}, instr[31], instr[7], instr[30:25], instr[11:8], 1'b0};
    wire [31:0] imm_u = {instr[31:12], 12'b0};
    wire [31:0] imm_j = {{11{instr[31]}}, instr[31], instr[19:12], instr[20], instr[30:21], 1'b0};

    reg ok;
    always @* begin
        // safe defaults
        ok = 1'b1;
        imm = 32'b0; alu_op = 4'b0000; reg_write = 1'b0; mem_read = 1'b0; mem_write = 1'b0;
        branch = 1'b0; jal = 1'b0; jalr = 1'b0; alu_a_pc = 1'b0; alu_b_imm = 1'b0; wb_sel = 2'b00;

        case (opcode)
            OP_LUI:   begin reg_write = 1; wb_sel = 2'd3; imm = imm_u; end
            OP_AUIPC: begin reg_write = 1; alu_a_pc = 1; alu_b_imm = 1; imm = imm_u; end
            OP_JAL:   begin reg_write = 1; jal = 1; wb_sel = 2'd2; imm = imm_j; end
            OP_JALR:  begin
                if (funct3 == 3'b000) begin reg_write = 1; jalr = 1; wb_sel = 2'd2; alu_b_imm = 1; imm = imm_i; end
                else ok = 1'b0;
            end
            OP_BR: begin
                if (funct3 == 3'b010 || funct3 == 3'b011) ok = 1'b0;
                else begin branch = 1; imm = imm_b; end
            end
            OP_LD: begin
                if (funct3 == 3'b011 || funct3 == 3'b110 || funct3 == 3'b111) ok = 1'b0;
                else begin reg_write = 1; mem_read = 1; wb_sel = 2'd1; alu_b_imm = 1; imm = imm_i; end
            end
            OP_ST: begin
                if (funct3 > 3'b010) ok = 1'b0;
                else begin mem_write = 1; alu_b_imm = 1; imm = imm_s; end
            end
            OP_IMM: begin
                reg_write = 1; alu_b_imm = 1; imm = imm_i;
                if (funct3 == 3'b001) begin
                    alu_op = 4'b0001;
                    if (funct7 != 7'b0000000) ok = 1'b0;
                end else if (funct3 == 3'b101) begin
                    if (funct7 == 7'b0000000)      alu_op = 4'b0101;
                    else if (funct7 == 7'b0100000) alu_op = 4'b1101;
                    else ok = 1'b0;
                end else alu_op = {1'b0, funct3};
            end
            OP_REG: begin
                reg_write = 1;
                if (funct7 == 7'b0000000) alu_op = {1'b0, funct3};
                else if (funct7 == 7'b0100000 && (funct3 == 3'b000 || funct3 == 3'b101)) alu_op = {1'b1, funct3};
                else ok = 1'b0;
            end
            OP_FENCE: if (funct3 != 3'b000) ok = 1'b0;   // FENCE = no-op; FENCE.I is not in RV32I
            default:  ok = 1'b0;
        endcase

        illegal = ~ok;
        if (!ok) begin
            imm = 32'b0; alu_op = 4'b0000; reg_write = 1'b0; mem_read = 1'b0; mem_write = 1'b0;
            branch = 1'b0; jal = 1'b0; jalr = 1'b0; alu_a_pc = 1'b0; alu_b_imm = 1'b0; wb_sel = 2'b00;
        end
    end
endmodule
