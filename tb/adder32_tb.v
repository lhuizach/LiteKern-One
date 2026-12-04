`timescale 1ns/1ps
module adder32_tb;
    reg  [31:0] a, b;
    reg         cin;
    wire [31:0] sum;
    wire        cout;
    integer errors, checks, i;
    reg [32:0] expected;

    adder32 dut (.a(a), .b(b), .cin(cin), .sum(sum), .cout(cout));

    task check(input [31:0] ta, input [31:0] tb, input tcin, input [127:0] name);
        begin
            a = ta; b = tb; cin = tcin;
            expected = {1'b0, ta} + {1'b0, tb} + tcin;  // independent reference
            #1;
            checks = checks + 1;
            if ({cout, sum} !== expected) begin
                errors = errors + 1;
                $display("FAIL %0s: %h + %h + %b got cout=%b sum=%h expected %h", name, ta, tb, tcin, cout, sum, expected);
            end
        end
    endtask

    initial begin
        $dumpfile("adder32.vcd");
        $dumpvars(0, adder32_tb);
        errors = 0; checks = 0;

        // edge cases
        check(0, 0, 0, "zero");
        check(0, 0, 1, "zero+cin");
        check(32'hFFFFFFFF, 0, 0, "ones+0");
        check(32'hFFFFFFFF, 0, 1, "ones+cin wraps");
        check(32'hFFFFFFFF, 1, 0, "ones+1 wraps");
        check(32'hFFFFFFFF, 32'hFFFFFFFF, 0, "ones+ones");
        check(32'hFFFFFFFF, 32'hFFFFFFFF, 1, "ones+ones+cin");
        check(32'h7FFFFFFF, 1, 0, "int max+1");
        check(32'h80000000, 32'h80000000, 0, "msb+msb");
        check(32'h55555555, 32'hAAAAAAAA, 0, "alternating");
        check(32'h55555555, 32'hAAAAAAAA, 1, "alternating+cin ripples all 32");
        check(32'h12345678, 32'h9ABCDEF0, 0, "mixed");
        // carry must ripple through every bit: 0xFFFFFFFF + 1 above; also from each position
        for (i = 0; i < 32; i = i + 1) begin
            check(32'h1 << i, 32'h1 << i, 0, "bit i + bit i");
            check((32'hFFFFFFFF << i), (32'h1 << i), 0, "ripple from bit i");
        end
        // random
        for (i = 0; i < 10000; i = i + 1)
            check($random, $random, $random, "random");

        $display("checks run: %0d, errors: %0d", checks, errors);
        if (errors == 0) $display("PASS");
        else             $display("FAILED");
        $finish;
    end
endmodule
