`timescale 1ns/1ps
module half_adder_tb;
    reg a, b;
    wire sum, carry;
    integer i, errors;
    reg [1:0] expected; // {carry, sum}

    half_adder dut (.a(a), .b(b), .sum(sum), .carry(carry));

    initial begin
        $dumpfile("half_adder.vcd");
        $dumpvars(0, half_adder_tb);
        errors = 0;
        for (i = 0; i < 4; i = i + 1) begin
            {a, b} = i[1:0];
            expected = a + b;      // independent check using Verilog's own +
            #1;
            if ({carry, sum} !== expected) begin
                errors = errors + 1;
                $display("FAIL a=%b b=%b got carry=%b sum=%b expected %b", a, b, carry, sum, expected);
            end else
                $display("ok   a=%b b=%b -> carry=%b sum=%b", a, b, carry, sum);
        end
        if (errors == 0) $display("PASS: all 4 cases correct");
        else             $display("FAILED: %0d errors", errors);
        $finish;
    end
endmodule
