### Debug mode (average of 20 runs)
| n | C (ms) | x86-64 (ms) | C / x86-64 | Correct? |
|---|---|---|---|---|
| 2^20 (1,048,576) | 5.389 | 1.330 | 4.05x | PASS |
| 2^24 (16,777,216) | 85.997 | 22.724 | 3.78x | PASS |
| 2^30 (1,073,741,824) | 5645.522 | 1654.307 | 3.41x | PASS |

### Release mode (average of 20 runs)
| n | C (ms) | x86-64 (ms) | C / x86-64 | Correct? |
|---|---|---|---|---|
| 2^20 (1,048,576) | 1.544 | 1.666 | 0.93x | PASS |
| 2^24 (16,777,216) | 23.286 | 24.263 | 0.96x | PASS |
| 2^30 (1,073,741,824) | 1595.348 | 1647.091 | 0.97x | PASS |

## Analysis

**Debug vs. Release.** In Debug mode the C kernel was 3.4x-4.1x slower than the
x86-64 kernel (e.g., 5645.5 ms vs 1654.3 ms at n = 2^30), because the compiler
does no optimization and keeps variables in memory. Release mode removed that gap:
the C kernel sped up around 3.5x over its Debug time (5645.5 ms -> 1595.3 ms at 2^30).
The x86-64 kernel is the same machine code in both modes, so its time is essentially
unchanged (1654.3 ms Debug vs 1647.1 ms Release at 2^30); small differences at
smaller n are run-to-run noise.

**C vs. x86-64 in Release.** The two kernels are within around 3-7% of each other
(C/x86-64 = 0.93-0.97), with C just slightly faster. The optimized C loop compiles to
essentially the same scalar movsd/mulsd/addsd sequence as the hand-written assembly,
so there is nothing for the compiler to improve on. Both results are bit-identical
and passed the correctness check at every size.

**Note on n.** 2^30 was run successfully (8 GiB per vector, 32 GB RAM), so no
reduction of n was needed.

## Video Link

https://drive.google.com/file/d/1SdDHkcNBGEmFH3n7nGdo2t_qvpJ4QprI/view?usp=sharinghttps://drive.google.com/file/d/1SdDHkcNBGEmFH3n7nGdo2t_qvpJ4QprI/view?usp=sharing    