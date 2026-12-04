`timescale 1ns/1ps
module alu_tb;
    reg  [31:0] a, b;
    reg  [3:0]  op;
    wire [31:0] result;
    integer errors, checks, i, j, k, n;
    reg [31:0] expected;
    reg [31:0] vals [0:15];
    reg [3:0]  ops  [0:9];

    alu dut (.a(a), .b(b), .op(op), .result(result));

    // Reference model: Verilog's own operators.
    function [31:0] reference(input [31:0] x, input [31:0] y, input [3:0] o);
        begin
            case (o)
                4'b0000: reference = x + y;
                4'b1000: reference = x - y;
                4'b0001: reference = x << y[4:0];
                4'b0010: reference = ($signed(x) < $signed(y)) ? 32'd1 : 32'd0;
                4'b0011: reference = (x < y) ? 32'd1 : 32'd0;
                4'b0100: reference = x ^ y;
                4'b0101: reference = x >> y[4:0];
                4'b1101: reference = $signed(x) >>> y[4:0];
                4'b0110: reference = x | y;
                4'b0111: reference = x & y;
                default: reference = 32'd0;
            endcase
        end
    endfunction

    task check(input [31:0] ta, input [31:0] tb, input [3:0] top);
        begin
            a = ta; b = tb; op = top; #1;
            expected = reference(ta, tb, top);
            checks = checks + 1;
            if (result !== expected) begin
                errors = errors + 1;
                if (errors <= 10)
                    $display("FAIL op=%b a=%h b=%h got %h expected %h", top, ta, tb, result, expected);
            end
        end
    endtask

    initial begin
        errors = 0; checks = 0;
        vals[0]=32'h00000000; vals[1]=32'h00000001; vals[2]=32'hFFFFFFFF; vals[3]=32'h7FFFFFFF;
        vals[4]=32'h80000000; vals[5]=32'h80000001; vals[6]=32'h55555555; vals[7]=32'hAAAAAAAA;
        vals[8]=32'h0000FFFF; vals[9]=32'hFFFF0000; vals[10]=32'h12345678; vals[11]=32'h9ABCDEF0;
        vals[12]=32'h0000001F; vals[13]=32'h00000020; vals[14]=32'hFFFFFFFE; vals[15]=32'h00000002;
        ops[0]=4'b0000; ops[1]=4'b1000; ops[2]=4'b0001; ops[3]=4'b0010; ops[4]=4'b0011;
        ops[5]=4'b0100; ops[6]=4'b0101; ops[7]=4'b1101; ops[8]=4'b0110; ops[9]=4'b0111;

        // 1. every edge value pair with every operation
        for (n = 0; n < 10; n = n + 1)
            for (i = 0; i < 16; i = i + 1)
                for (j = 0; j < 16; j = j + 1)
                    check(vals[i], vals[j], ops[n]);

        // 2. every shift amount 0..31 for the three shifts and several values
        for (k = 0; k < 32; k = k + 1)
            for (i = 0; i < 16; i = i + 1) begin
                check(vals[i], k, 4'b0001);
                check(vals[i], k, 4'b0101);
                check(vals[i], k, 4'b1101);
            end

        // 3. unused op codes must give 0
        for (k = 0; k < 16; k = k + 1)
            if (k != 0 && k != 8 && k != 1 && k != 2 && k != 3 && k != 4 && k != 5 && k != 13 && k != 6 && k != 7)
                for (i = 0; i < 16; i = i + 1) check(vals[i], vals[15-i], k[3:0]);

        // 4. random values, every operation
        for (n = 0; n < 10; n = n + 1)
            for (i = 0; i < 20000; i = i + 1)
                check($random, $random, ops[n]);

        $display("checks run: %0d, errors: %0d", checks, errors);
        if (errors == 0) $display("PASS"); else $display("FAILED");
        $finish;
    end
endmodule
