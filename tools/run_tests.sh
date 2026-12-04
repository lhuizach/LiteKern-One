#!/bin/bash
# Run every simulation test and print a summary. Usage: tools/run_tests.sh   (from the repo root)
set -u
cd "$(dirname "$0")/.."
mkdir -p build
fail=0
run() {  # name, command...
    local name="$1"; shift
    local out; out=$("$@" 2>&1)
    local last; last=$(echo "$out" | grep -E "PASS|FAILED|FAIL" | tail -1)
    echo "$out" | grep -E "checks run|vectors:|mismatches|passed," | tail -1
    printf '  %-14s %s\n' "$name" "${last:-NO RESULT}"
    echo "$last" | grep -q "^PASS" || fail=1
}
RTL="rtl/half_adder.v rtl/full_adder.v rtl/adder32.v rtl/alu.v rtl/regfile.v rtl/decoder.v"
iv() { iverilog -g2012 -o build/$1.vvp $2 && vvp build/$1.vvp; }
run encoder python3 -I tools/check_encoder.py
python3 -I tools/gen_decoder_vectors.py build/decoder_vectors.mem
run half_adder  iv half_adder  "rtl/half_adder.v tb/half_adder_tb.v"
run full_adder  iv full_adder  "rtl/half_adder.v rtl/full_adder.v tb/full_adder_tb.v"
run adder32     iv adder32     "rtl/half_adder.v rtl/full_adder.v rtl/adder32.v tb/adder32_tb.v"
run alu         iv alu         "rtl/half_adder.v rtl/full_adder.v rtl/adder32.v rtl/alu.v tb/alu_tb.v"
run regfile     iv regfile     "rtl/regfile.v tb/regfile_tb.v"
run decoder     iv decoder     "rtl/decoder.v tb/decoder_tb.v"
run riscv-tests tools/run_riscv_tests.sh
[ $fail = 0 ] && echo "ALL TESTS PASSED" || echo "SOME TESTS FAILED"
exit $fail
