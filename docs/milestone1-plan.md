# Milestone 1 plan: adders

Step 1 (now): half adder. Adds two 1-bit numbers a and b.
  sum   = a XOR b   (1 when exactly one input is 1)
  carry = a AND b   (1 only when both are 1)
Test: try all 4 input combinations (truth table) and compare with the expected result.
Step 2 (later, after approval): full adder (adds a carry-in), then 32-bit adder.

## Step 2 plan: full adder
Adds a, b and a carry-in (cin). Built from two half adders and an OR gate:
  half adder 1: a + b           -> s1, c1
  half adder 2: s1 + cin        -> sum, c2
  cout = c1 OR c2
Test: all 8 combinations of (a, b, cin), compared with Verilog's own a+b+cin.
Then check the test can fail by breaking a copy of the design.

## Step 3 plan: 32-bit adder
Chain 32 full adders. Bit 0 gets cin from outside; each cout feeds the next bit's cin;
the last cout is the carry-out of the whole number. Result wraps around if it does not fit in 32 bits.
Test: edge cases (0+0, all ones, overflow wrap, carry rippling through all 32 bits,
single-bit cases for each position, cin on/off) plus 10,000 random pairs, all checked
against Verilog's own {cout,sum} = a + b + cin. Then break a copy to prove the test can fail.
