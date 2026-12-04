// Half adder: adds two 1-bit inputs.
module half_adder (
    input  wire a,
    input  wire b,
    output wire sum,
    output wire carry
);
    assign sum   = a ^ b;  // XOR
    assign carry = a & b;  // AND
endmodule
