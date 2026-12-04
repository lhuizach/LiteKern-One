// RV32I ALU. op = {funct7[5], funct3}.
module alu (
    input  wire [31:0] a,
    input  wire [31:0] b,
    input  wire [3:0]  op,
    output reg  [31:0] result
);
    localparam ADD = 4'b0000, SUB = 4'b1000, SLL = 4'b0001, SLT = 4'b0010,
               SLTU = 4'b0011, XOR = 4'b0100, SRL = 4'b0101, SRA = 4'b1101,
               OR = 4'b0110, AND = 4'b0111;

    // ---- adder / subtractor: a + b  or  a + ~b + 1 ----
    wire        sub    = (op == SUB) | (op == SLT) | (op == SLTU);
    wire [31:0] b_in   = sub ? ~b : b;
    wire [31:0] add_sum;
    wire        add_cout;
    adder32 adder (.a(a), .b(b_in), .cin(sub), .sum(add_sum), .cout(add_cout));

    // ---- comparisons (from the subtraction a - b) ----
    wire lt_signed   = (a[31] != b[31]) ? a[31] : add_sum[31];
    wire lt_unsigned = ~add_cout;           // no carry-out means a borrow happened

    // ---- barrel shifter: shift right in 5 stages; left shift = reverse, shift, reverse ----
    wire        is_left = (op == SLL);
    wire        fill    = (op == SRA) ? a[31] : 1'b0;
    wire [4:0]  shamt   = b[4:0];

    function [31:0] reverse(input [31:0] x);
        integer k;
        begin
            for (k = 0; k < 32; k = k + 1) reverse[k] = x[31-k];
        end
    endfunction

    wire [31:0] s0 = is_left ? reverse(a) : a;
    wire [31:0] s1 = shamt[0] ? {{1{fill}},  s0[31:1]}  : s0;
    wire [31:0] s2 = shamt[1] ? {{2{fill}},  s1[31:2]}  : s1;
    wire [31:0] s3 = shamt[2] ? {{4{fill}},  s2[31:4]}  : s2;
    wire [31:0] s4 = shamt[3] ? {{8{fill}},  s3[31:8]}  : s3;
    wire [31:0] s5 = shamt[4] ? {{16{fill}}, s4[31:16]} : s4;
    wire [31:0] shifted = is_left ? reverse(s5) : s5;

    always @* begin
        case (op)
            ADD:  result = add_sum;
            SUB:  result = add_sum;
            SLL:  result = shifted;
            SRL:  result = shifted;
            SRA:  result = shifted;
            SLT:  result = {31'b0, lt_signed};
            SLTU: result = {31'b0, lt_unsigned};
            XOR:  result = a ^ b;
            OR:   result = a | b;
            AND:  result = a & b;
            default: result = 32'b0;
        endcase
    end
endmodule
