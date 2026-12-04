`timescale 1ns/1ps
module regfile_tb;
    reg         clk, we;
    reg  [4:0]  waddr, raddr1, raddr2;
    reg  [31:0] wdata;
    wire [31:0] rdata1, rdata2;
    reg  [31:0] model [0:31];     // reference model: a plain array
    integer errors, checks, i, j, n;

    regfile dut (.clk(clk), .we(we), .waddr(waddr), .wdata(wdata),
                 .raddr1(raddr1), .raddr2(raddr2), .rdata1(rdata1), .rdata2(rdata2));

    // One clock cycle: apply inputs, check reads (old values), clock, update model.
    task cycle(input w, input [4:0] wa, input [31:0] wd, input [4:0] r1, input [4:0] r2);
        reg [31:0] e1, e2;
        begin
            we = w; waddr = wa; wdata = wd; raddr1 = r1; raddr2 = r2;
            #1;
            e1 = (r1 == 0) ? 32'b0 : model[r1];
            e2 = (r2 == 0) ? 32'b0 : model[r2];
            checks = checks + 2;
            if (rdata1 !== e1) begin errors = errors + 1;
                if (errors <= 10) $display("FAIL port1 x%0d got %h expected %h", r1, rdata1, e1); end
            if (rdata2 !== e2) begin errors = errors + 1;
                if (errors <= 10) $display("FAIL port2 x%0d got %h expected %h", r2, rdata2, e2); end
            clk = 1; #1;
            if (w && wa != 0) model[wa] = wd;
            clk = 0; #1;
        end
    endtask

    initial begin
        errors = 0; checks = 0; clk = 0;
        for (i = 0; i < 32; i = i + 1) model[i] = 32'b0;

        // 1. everything reads 0 at start
        for (i = 0; i < 32; i = i + 1) cycle(0, 0, 0, i, 31 - i);

        // 2. write a different pattern into every register (including x0, which must ignore it)
        for (i = 0; i < 32; i = i + 1) cycle(1, i, 32'hA5000000 + i * 32'h01010101 + 1, 0, 0);
        // read back every register on both ports, all pairings
        for (i = 0; i < 32; i = i + 1)
            for (j = 0; j < 32; j = j + 1) cycle(0, 0, 0, i, j);

        // 3. write with we=0 must change nothing (even to an address with a new value)
        for (i = 0; i < 32; i = i + 1) cycle(0, i, 32'hDEADBEEF, i, i);
        for (i = 0; i < 32; i = i + 1) cycle(0, 0, 0, i, i);

        // 4. reading the register being written returns the OLD value, new one next cycle
        cycle(1, 5'd7, 32'h11111111, 5'd7, 5'd7);
        cycle(1, 5'd7, 32'h22222222, 5'd7, 5'd7);
        cycle(0, 0, 0, 5'd7, 5'd7);

        // 5. x0 stays 0 whatever we write to it
        cycle(1, 5'd0, 32'hFFFFFFFF, 5'd0, 5'd0);
        cycle(0, 0, 0, 5'd0, 5'd0);

        // 6. extreme values in registers 1 and 31
        cycle(1, 5'd1,  32'hFFFFFFFF, 5'd1, 5'd31);
        cycle(1, 5'd31, 32'h80000000, 5'd1, 5'd31);
        cycle(0, 0, 0, 5'd1, 5'd31);

        // 7. random reads and writes
        for (n = 0; n < 50000; n = n + 1)
            cycle($random, $random, $random, $random, $random);

        $display("checks run: %0d, errors: %0d", checks, errors);
        if (errors == 0) $display("PASS"); else $display("FAILED");
        $finish;
    end
endmodule
