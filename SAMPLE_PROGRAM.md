# Sample Program

This sample program counts down from 5, subtracting 1 each CPU cycle.

## Machine Code

```assembly
20 1A : Load value at address 16 into x3
24 22 : Load value at address 18 into x4
88 D8 : x3 = x3 - x4
FC 5C : Jump to subtraction instruction if x3 != 0
28 1B : Store value in x3 at address 20 (will store 0)
F0 00 : ECALL (halt)
00 00 : Padding at end of text segment
00 00 : Padding at end of text segment
00 05 : 5
00 01 : 1
```
