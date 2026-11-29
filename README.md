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
- OS: Ubuntu 22.04 LTS (x86_64)
- Compiler: GCC 11.4.0 (with built-in AddressSanitizer support)
- Compile flags: `-fsanitize=address -g` (detection), `-O2` (benchmark)

## Test Cases
We wrote several small C test programs to verify ASan’s capabilities, covering bug types mentioned in the paper:

| # | Source File | Bug Type | ASan Detection | Log |
|---|-------------|----------|----------------|-----|
| 1 | `test_heap_uaf.c` | Heap-use-after-free | ✅ `heap-use-after-free` | `logs/test_heap_uaf.log` |
| 2 | `test_heap_overflow.c` | Heap-buffer-overflow | ✅ `heap-buffer-overflow` | `logs/test_heap_overflow.log` |
| 3 | `test_stack_overflow.c` | Stack-buffer-overflow | ✅ `stack-buffer-overflow` | `logs/test_stack_overflow.log` |
| 4 | `test_global_overflow.c` | Global-buffer-overflow | ✅ `global-buffer-overflow` | `logs/test_global_overflow.log` |
| 5 | `test_memcpy_param_overlap.c` | memcpy-param-overlap | ✅ `memcpy-param-overlap` | `logs/test_memcpy_param_overlap.log` |

## Compile & Run
```bash
# Heap use-after-free
gcc -fsanitize=address -g test_heap_uaf.c -o uaf && ./uaf

# Heap buffer overflow
gcc -fsanitize=address -g test_heap_overflow.c -o heapof && ./heapof

# Stack buffer overflow
gcc -fsanitize=address -g test_stack_overflow.c -o stackof && ./stackof

# Global buffer overflow
gcc -fsanitize=address -g test_global_overflow.c -o globalof && ./globalof

# memcpy parameter overlap (extended test)
gcc -fsanitize=address -g test_memcpy_param_overlap.c -o memoverlap && ./memoverlap
```

> **Environment**: Ubuntu 22.04, GCC 11.4.0 with AddressSanitizer support.
> Each program triggers a memory error and ASan prints a detailed diagnostic report including shadow memory state.

## Test Results
All 5 test cases were successfully compiled and executed. ASan correctly identified each memory error type:

- **heap-use-after-free**: Write to freed heap memory detected at `test_heap_uaf.c:9`
- **heap-buffer-overflow**: Out-of-bounds write past 16-byte heap allocation at `test_heap_overflow.c:10`
- **stack-buffer-overflow**: Stack array overflow (`buf[5]` on `int buf[4]`) at `test_stack_overflow.c:9`
- **global-buffer-overflow**: Global array overflow (`g_buf[4]` on `int g_buf[4]`) at `test_global_overflow.c:10`
- **memcpy-param-overlap**: Overlapping source/destination in `memcpy()` detected by intercepted libc call

Full ASan error reports with shadow memory dumps are available in the `logs/` directory.

## Performance Benchmark (Paper vs. Ours)

We ran a synthetic malloc/free-intensive benchmark (1M iterations, 1000-element int array) with and without ASan instrumentation. Each configuration was run 5 times.

| Metric | Paper (SPEC CPU2006) | Ours (synthetic benchmark) |
|--------|----------------------|----------------------------|
| Runtime slowdown | 1.73× (73% overhead) | 3.19× (219% overhead) |
| Plain runtime | — | 0.7134 ± 0.0338 s |
| ASan runtime | — | 2.2762 ± 0.0958 s |

> **Note**: The paper's 1.73× is the average across SPEC CPU2006 benchmarks. Our synthetic workload is intentionally malloc-heavy, which stresses ASan's redzone insertion and quarantine mechanisms more than typical programs, resulting in higher overhead. This demonstrates that ASan's cost is workload-dependent.

### How to reproduce the benchmark
```bash
gcc -O2 bench.c -o bench_plain
gcc -O2 -fsanitize=address -g bench.c -o bench_asan

# Run 5 times each
for i in 1 2 3 4 5; do ./bench_plain; done
for i in 1 2 3 4 5; do ./bench_asan; done
```

Full results: `logs/benchmark_results.txt`