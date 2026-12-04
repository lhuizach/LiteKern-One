`timescale 1ns/1ps
module full_adder_tb;
    reg a, b, cin;
    wire sum, cout;
    integer i, errors;
    reg [1:0] expected; // {cout, sum}

    full_adder dut (.a(a), .b(b), .cin(cin), .sum(sum), .cout(cout));

    initial begin
        $dumpfile("full_adder.vcd");
        $dumpvars(0, full_adder_tb);
        errors = 0;
        for (i = 0; i < 8; i = i + 1) begin
            {a, b, cin} = i[2:0];
            expected = a + b + cin;   // independent check
            #1;
            if ({cout, sum} !== expected) begin
                errors = errors + 1;
                $display("FAIL a=%b b=%b cin=%b got cout=%b sum=%b expected %b", a, b, cin, cout, sum, expected);
            end else
                $display("ok   a=%b b=%b cin=%b -> cout=%b sum=%b", a, b, cin, cout, sum);
        end
        if (errors == 0) $display("PASS: all 8 cases correct");
        else             $display("FAILED: %0d errors", errors);
        $finish;
    end
endmodule
