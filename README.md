# CS340‑ASAN‑Reproduction
Project reproduction for paper: *AddressSanitizer: A Fast Address Sanity Checker*

## Basic Paper Information
- **Title**: AddressSanitizer: A Fast Address Sanity Checker
- **Authors**: Konstantin Serebryany, Derek Bruening, Alexander Potapenko, Dmitry Vyukov (Google)
- **Conference**: USENIX ATC 2012
- **Subject**: A low‑overhead memory error detector for C/C++

## Paper Abstract
Memory‑safety bugs such as buffer overflow and use‑after‑free are critical problems for C/C++ programs.
Existing memory‑checking tools are either very slow or have limited bug‑detection coverage.

AddressSanitizer(ASan) uses **shadow memory** and compile‑time instrumentation to detect memory errors.
It can detect out‑of‑bounds access on heap / stack / global variables, as well as heap use‑after‑free.
The average runtime slowdown is only **73%**, with 3.37× memory overhead.
ASan found more than 300 previously unknown bugs in Chromium and many other open‑source software.

## Core Idea
ASan contains two major components:
1. **Compiler Instrumentation(LLVM pass)**
Insert check logic before every memory load/store.
Poison redzones are placed around stack and global variables at compile‑time.

2. **Runtime Library**
- Replace `malloc()` / `free()` with custom allocator.
- Insert poisoned redzones around heap‑allocated memory.
- Put freed memory into **quarantine FIFO queue**, delay memory reuse to improve use‑after‑free detection rate.
- Print detailed bug report with allocation / deallocation stack trace.

### Shadow Memory Encoding
1/8 of virtual address space is reserved for shadow memory.
Mapping formula:
`ShadowAddr = (Addr >> 3) + Offset`
One shadow byte represents 8 bytes of application memory:
- `0`: all 8 bytes are valid for access
- `1~7`: first k bytes valid, rest bytes invalid
- Negative value: memory is poisoned (redzone / freed memory)

## Limitations (False Negatives)
ASan has **zero false positives**, but exists false‑negative scenarios:
1. Partially out‑of‑bounds unaligned memory access may escape detection.
2. Out‑of‑bounds jump into another valid allocated memory block.
3. Quarantine queue drains; freed memory gets reused before use‑after‑free access.

You can tune heap redzone size and quarantine size to reduce false negatives.

## Reproduction Environment
- OS: Linux
- Compiler: Clang (with built‑in AddressSanitizer support)
- Compile flag: `-fsanitize=address -g`

## Test Cases
We write several small C test programs to verify ASan’s capabilities, covering bug types mentioned in the paper:
1. `test_heap_uaf.c` — heap‑use‑after‑free
2. `test_heap_overflow.c` — heap‑buffer‑overflow
3. `test_stack_overflow.c` — stack‑buffer‑overflow
4. `test_global_overflow.c` — global‑buffer‑overflow
## Compile & Run
```bash
gcc -fsanitize=address test_heap_uaf.c -o uaf && ./uaf
gcc -fsanitize=address test_heap_overflow.c -o heapof && ./heapof
gcc -fsanitize=address test_stack_overflow.c -o stackof && ./stackof
gcc -fsanitize=address test_global_overflow.c -o globalof && ./globalof
```
> Environment: GCC with AddressSanitizer support. Each program will crash and print ASan error report.
