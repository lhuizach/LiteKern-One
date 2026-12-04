// Minimal test environment so the official riscv-tests "rv32ui" tests run on KernCore.
// The real environment needs CSRs and ECALL, which KernCore does not have, so the result is
// reported by writing to a fixed address instead: tohost = 0xFFF0 (see link.ld and tb/soc_tb.v).
//   pass: writes 1.   fail: writes (test number << 1) | 1.
#ifndef _KERNCORE_RISCV_TEST_H
#define _KERNCORE_RISCV_TEST_H

#define TOHOST_ADDR 0xFFF0
#define TESTNUM gp

#define RVTEST_RV32U
#define RVTEST_RV64U

#define RVTEST_CODE_BEGIN \
    .section .text.init;  \
    .align 2;             \
    .globl _start;        \
_start:

#define RVTEST_CODE_END
#define RVTEST_DATA_BEGIN .align 4; .global begin_signature; begin_signature:
#define RVTEST_DATA_END   .align 4; .global end_signature;   end_signature:

#define RVTEST_PASS        \
    li   a0, 1;            \
    li   t0, TOHOST_ADDR;  \
    sw   a0, 0(t0);        \
1:  j    1b;

#define RVTEST_FAIL        \
    slli a0, TESTNUM, 1;   \
    ori  a0, a0, 1;        \
    li   t0, TOHOST_ADDR;  \
    sw   a0, 0(t0);        \
1:  j    1b;

#endif
