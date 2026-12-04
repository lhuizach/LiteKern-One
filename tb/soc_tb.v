`timescale 1ns/1ps
// Tiny computer for tests: KernCore + 64 KB of memory (code and data in the same memory).
// Program is loaded from the file given by +prog=<file.mem>. The program reports its result by storing to
// TOHOST (0xFFF0): value 1 = pass, anything else = fail (value >> 1 is the failing test number).
module soc_tb;
    localparam TOHOST = 32'h0000_FFF0;
    localparam MAX_CYCLES = 20000;

    reg clk = 0, rst = 1;
    always #5 clk = ~clk;

    reg [31:0] mem [0:16383];                 // 16384 words = 64 KB
    wire [31:0] imem_addr, imem_data, dmem_addr, dmem_wdata, dmem_rdata;
    wire [3:0]  dmem_wstrb;
    wire        dmem_we, dmem_re, illegal_instr;

    kerncore cpu (.clk(clk), .rst(rst), .imem_addr(imem_addr), .imem_data(imem_data),
                  .dmem_addr(dmem_addr), .dmem_wdata(dmem_wdata), .dmem_wstrb(dmem_wstrb), .dmem_we(dmem_we),
                  .dmem_re(dmem_re), .dmem_rdata(dmem_rdata), .illegal_instr(illegal_instr));

    assign imem_data  = mem[imem_addr[15:2]];
    assign dmem_rdata = mem[dmem_addr[15:2]];

    always @(posedge clk)
        if (dmem_we && dmem_addr != TOHOST) begin
            if (dmem_wstrb[0]) mem[dmem_addr[15:2]][7:0]   <= dmem_wdata[7:0];
            if (dmem_wstrb[1]) mem[dmem_addr[15:2]][15:8]  <= dmem_wdata[15:8];
            if (dmem_wstrb[2]) mem[dmem_addr[15:2]][23:16] <= dmem_wdata[23:16];
            if (dmem_wstrb[3]) mem[dmem_addr[15:2]][31:24] <= dmem_wdata[31:24];
        end

    reg [1023:0] progfile;
    integer cycles = 0, illegal_count = 0, i;
    initial begin
        for (i = 0; i < 16384; i = i + 1) mem[i] = 32'h0000_0013;   // nop
        if (!$value$plusargs("prog=%s", progfile)) begin $display("no +prog=file given"); $finish; end
        $readmemh(progfile, mem);
        if (!$test$plusargs("quiet")) $display("loaded %0s", progfile);
        repeat (3) @(negedge clk);   // change reset away from the clock edge (avoids a race)
        rst = 0;
    end

    always @(posedge clk) if (!rst) begin
        cycles = cycles + 1;
        if ($test$plusargs("trace") && cycles < 60) $display("  cycle %0d pc=%h instr=%h", cycles, imem_addr, imem_data);
        if (illegal_instr) illegal_count = illegal_count + 1;
        if (dmem_we && dmem_addr == TOHOST) begin
            if (dmem_wdata == 32'd1) $display("PASS (%0d cycles)", cycles);
            else                     $display("FAIL at test number %0d (tohost=%0d, %0d cycles)", dmem_wdata >> 1, dmem_wdata, cycles);
            $finish;
        end
        if (cycles >= MAX_CYCLES) begin $display("FAIL timeout after %0d cycles (pc=%h)", cycles, imem_addr); $finish; end
    end
endmodule
