#!/bin/bash
# Run the official riscv-tests "rv32ui" suite on KernCore in simulation. Usage: tools/run_riscv_tests.sh [rtl_core_file]
# Needs: riscv64-unknown-elf-gcc, iverilog, git (network, first time only, to fetch riscv-tests).
set -u
cd "$(dirname "$0")/.."
CORE_RTL=${1:-rtl/kerncore.v}
COMMIT=9117a35d5a906a1380d50d4d6b87be5e6d29be82      # riscv-tests version used
SKIP="fence_i ma_data"       # fence_i needs Zifencei; ma_data tests misaligned access (not supported by KernCore)
T=build/riscv-tests
if [ ! -d $T ]; then
    git clone -q https://github.com/riscv-software-src/riscv-tests $T && git -C $T checkout -q $COMMIT || { echo "could not fetch riscv-tests"; exit 2; }
fi
OUT=${OUT:-build/rv32ui}; mkdir -p $OUT
RTL="rtl/half_adder.v rtl/full_adder.v rtl/adder32.v rtl/alu.v rtl/regfile.v rtl/decoder.v $CORE_RTL"
iverilog -g2012 -o $OUT/soc.vvp $RTL tb/soc_tb.v || exit 2
pass=0; fail=0; failed=""
: > $OUT/results.txt
for src in $T/isa/rv32ui/*.S sw/tests/*.S; do
    n=$(basename $src .S)
    case " $SKIP " in *" $n "*) continue;; esac
    riscv64-unknown-elf-gcc -march=rv32i -mabi=ilp32 -mno-relax -static -nostdlib -nostartfiles \
        -I sw/riscv-tests-env -I $T/isa/macros/scalar -T sw/riscv-tests-env/link.ld $src -o $OUT/$n.elf 2>$OUT/$n.log || { echo "  $n BUILD FAILED"; cat $OUT/$n.log | head -5; fail=$((fail+1)); failed="$failed $n"; continue; }
    riscv64-unknown-elf-objcopy -O binary $OUT/$n.elf $OUT/$n.bin
    python3 -I tools/bin2hex.py $OUT/$n.bin $OUT/$n.mem
    res=$(vvp $OUT/soc.vvp +prog=$OUT/$n.mem +quiet | grep -E "^(PASS|FAIL)" | head -1)
    printf '  %-10s %s\n' "$n" "${res:-NO RESULT}" | tee -a $OUT/results.txt
    case "$res" in PASS*) pass=$((pass+1));; *) fail=$((fail+1)); failed="$failed $n";; esac
done
echo "rv32ui + extra: $pass passed, $fail failed (skipped: $SKIP)${failed:+; failed:$failed}"
[ $fail = 0 ] && echo "PASS" || echo "FAILED"
[ $fail = 0 ]
