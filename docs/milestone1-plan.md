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
