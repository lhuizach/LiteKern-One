# Extra KernCore tests for things the official rv32ui suite does not check.
#  2: jalr clears bit 0 of its target
#  3: jalr with rd == rs1 reads rs1 before writing the link
#  4: writes to x0 are ignored (alu, load, jal link)
#  5: a loop: sum 1..100 = 5050, stored to memory and read back
#  6: store then load of the same word, bytes written separately (strobes)
#  7: negative branch offset (loop counting down)
#  8: lui/auipc with the top bit set
#include "riscv_test.h"
RVTEST_RV32U
RVTEST_CODE_BEGIN

  li TESTNUM, 2
  la t0, t2_target
  addi t0, t0, 1              # odd address
  jalr ra, 0(t0)
t2_after:
  j fail
t2_target:
  la t1, t2_after
  bne ra, t1, fail

  li TESTNUM, 3
  la ra, t3_target
  jalr ra, 0(ra)
t3_after:
  j fail
t3_target:
  la t1, t3_after
  bne ra, t1, fail

  li TESTNUM, 4
  addi x0, x0, 5
  bne x0, zero, fail
  la t0, data
  lw x0, 0(t0)
  bne x0, zero, fail
  jal x0, t4_next
  j fail
t4_next:
  bne x0, zero, fail

  li TESTNUM, 5
  li t0, 0
  li t1, 1
  li t2, 101
t5_loop:
  add t0, t0, t1
  addi t1, t1, 1
  bne t1, t2, t5_loop
  la t3, data
  sw t0, 4(t3)
  lw t4, 4(t3)
  li t5, 5050
  bne t4, t5, fail

  li TESTNUM, 6
  la t3, data
  li t0, 0x11
  li t1, 0x22
  li t2, 0x33
  li t4, 0x44
  sb t0, 8(t3)
  sb t1, 9(t3)
  sb t2, 10(t3)
  sb t4, 11(t3)
  lw t5, 8(t3)
  li t6, 0x44332211
  bne t5, t6, fail
  li t0, 0xAABB
  sh t0, 8(t3)
  lw t5, 8(t3)
  li t6, 0x4433AABB
  bne t5, t6, fail
  li t0, 0xCCDD
  sh t0, 10(t3)
  lw t5, 8(t3)
  li t6, 0xCCDDAABB
  bne t5, t6, fail

  li TESTNUM, 7
  li t0, 10
  li t1, 0
t7_loop:
  addi t1, t1, 3
  addi t0, t0, -1
  bgt t0, zero, t7_loop
  li t2, 30
  bne t1, t2, fail

  li TESTNUM, 8
  lui t0, 0x80000
  li t1, 0x80000000
  bne t0, t1, fail
  auipc t2, 0x80000
  auipc t3, 0
  li t4, 0x7FFFFFFC           # the first auipc is 4 bytes before the second
  sub t2, t2, t3
  bne t2, t4, fail

  RVTEST_PASS
fail:
  RVTEST_FAIL

  .data
RVTEST_DATA_BEGIN
data: .word 0x12345678, 0, 0, 0
RVTEST_DATA_END
