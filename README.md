# x86-to-C Interface Programming Project — Single-Precision Dot Product (`sdot`)

**Course:** LBYARCH  
**Group Members:**
- Jerry King H. Deveza
- Jianna Clarisse Moraga

---

## Project Overview

This project implements and benchmarks a single-precision floating-point dot product kernel (`sdot`) in both **C** and **x86-64 assembly** (interfaced via the Windows x64 calling convention):

$$\text{sdot} = \sum_{i=0}^{n-1} A[i] \cdot B[i]$$

- **C Kernel (`sdot_c` in [`sdot.c`](sdot.c)):** Computes the dot product sequentially using single-precision `float` arithmetic.
- **x86-64 Assembly Kernel (`sdot_asm` in [`sdot_asm.asm`](sdot_asm.asm)):** Written in NASM syntax following the Microsoft x64 ABI (`ecx = n`, `rdx = A`, `r8 = B`, `r9 = &sdot`). Uses scalar SSE floating-point instructions (`xorps`, `movss`, `mulss`, `addss`) with `xmm0` as the running accumulator and `xmm1` as the element-wise product register, writing the final result to `[r9]`.
- **Benchmarking & Verification Harness ([`sdot.c`](sdot.c)):**
  - Initializes vectors `A` and `B` with reproducible pseudo-random floats in `[-1.0, 1.0]` (`srand(43)`).
  - Measures execution time using Windows high-resolution timers (`QueryPerformanceCounter` / `QueryPerformanceFrequency`), averaged over **20 runs** per kernel and vector size.
  - Tests vector sizes **`n = 2^20`** (4.00 MB/vector), **`n = 2^24`** (64.00 MB/vector), and **`n = 2^28`** (1,024.00 MB/vector). The largest test size was reduced from `2^30` to `2^28` due to system RAM constraints (`2^30` requires 4 GB per vector, or 8 GB total).
  - Validates the x86-64 output against the C reference implementation after each size test.

---

## Comparative Execution Time Tables

Full 20-run per-iteration logs are available in [`results/results_debug.txt`](results/results_debug.txt) and [`results/results_release.txt`](results/results_release.txt).

### Debug Mode

| Vector Size (`n`) | Elements | C Avg Time (ms) | x86-64 Avg Time (ms) | Speedup (`C / ASM`) | Dot Product (`sdot`) | Correctness Check |
| :--- | ---: | ---: | ---: | ---: | ---: | :--- |
| `2^20` | 1,048,576 | 5.227020 | 1.356535 | **3.85x** | -46.493603 | `PASSED` (`diff = 0.000000`) |
| `2^24` | 16,777,216 | 91.288940 | 22.648210 | **4.03x** | 257.867401 | `PASSED` (`diff = 0.000000`) |
| `2^28` | 268,435,456 | 1390.393345 | 373.031110 | **3.73x** | -4423.123047 | `PASSED` (`diff = 0.000000`) |

### Release Mode

| Vector Size (`n`) | Elements | C Avg Time (ms) | x86-64 Avg Time (ms) | Speedup (`C / ASM`) | Dot Product (`sdot`) | Correctness Check |
| :--- | ---: | ---: | ---: | ---: | ---: | :--- |
| `2^20` | 1,048,576 | 1.302225 | 1.375395 | **0.95x** | -46.493603 | `PASSED` (`diff = 0.000000`) |
| `2^24` | 16,777,216 | 21.128950 | 21.476825 | **0.98x** | 257.867401 | `PASSED` (`diff = 0.000000`) |
| `2^28` | 268,435,456 | 294.487420 | 291.459650 | **1.01x** | -4423.123047 | `PASSED` (`diff = 0.000000`) |

---

## Performance Analysis

### Debug Mode
In Debug mode, the hand-written x86-64 assembly kernel consistently outperforms the C kernel by **3.73x–4.03x** across all three vector sizes. With compiler optimizations disabled (`/Od`), MSVC generates unoptimized machine code for `sdot_c` that repeatedly loads and stores loop variables (`i`, `sum`, and array pointers) to and from stack memory on every iteration, alongside extra debug checks. In contrast, `sdot_asm` is assembled directly as written, keeping the loop index (`rax`), upper bound (`rcx`), and floating-point accumulator (`xmm0`) strictly in CPU registers throughout the loop.

### Release Mode
In Release mode, execution times for C and x86-64 converge to nearly identical values (**0.95x–1.01x**, within ~1–5% of each other). MSVC Release optimizations (`/O2`) eliminate stack spills in `sdot_c` and promote loop counters and the accumulator into registers, generating a tight scalar loop comparable to `sdot_asm`. Furthermore, because IEEE-754 floating-point addition is non-associative, the compiler preserves strict sequential evaluation order under default `/fp:precise` semantics rather than reordering additions into packed SIMD reductions. Consequently, both kernels perform the same sequential scalar `mulss`/`addss` dependency chain in identical order—explaining both the matched runtime and the exact `diff = 0.000000` result.

### Scaling & Memory Bandwidth
Each step from `2^20` to `2^24` to `2^28` represents a **16x** increase in element count (from 8 MB total working set across `A` and `B`, to 128 MB, to 2 GB). Execution times scale roughly linearly with this 16x jump:
- **Debug Mode:** C scales by `17.46x` (`2^20 → 2^24`) and `15.23x` (`2^24 → 2^28`); x86-64 scales by `16.70x` and `16.47x`.
- **Release Mode:** C scales by `16.23x` (`2^20 → 2^24`) and `13.94x` (`2^24 → 2^28`); x86-64 scales by `15.62x` and `13.57x`.

Once the combined vector footprint exceeds CPU L2/L3 cache capacity (particularly at `2^24` and `2^28`), both kernels become **memory-bandwidth bound**, with runtime dominated by streaming `A[i]` and `B[i]` from main memory and the scalar `addss` loop-carried latency.

---

## Correctness Check Screenshots

Each program run executes and displays both the **C Version** and **x86-64 Version** side by side along with the automated correctness check (`PASSED`, `diff = 0.000000`).

### Debug Mode (C & x86-64 Output)

![Debug Mode Summary and Correctness Check](screenshots/Debug_Mode/image.png)

<details>
<summary>Debug Mode — Per-Run Execution Time Breakdown (20 Runs)</summary>

- **n = 2^20**
  ![Debug Mode n=2^20 Breakdown](screenshots/Debug_Mode/image%281%29.png)
- **n = 2^24**
  ![Debug Mode n=2^24 Breakdown](screenshots/Debug_Mode/image%282%29.png)
- **n = 2^28**
  ![Debug Mode n=2^28 Breakdown](screenshots/Debug_Mode/image%283%29.png)

</details>

### Release Mode (C & x86-64 Output)

![Release Mode Summary and Correctness Check](screenshots/Release_mode/image.png)

<details>
<summary>Release Mode — Per-Run Execution Time Breakdown (20 Runs)</summary>

- **n = 2^20**
  ![Release Mode n=2^20 Breakdown](screenshots/Release_mode/image%281%29.png)
- **n = 2^24**
  ![Release Mode n=2^24 Breakdown](screenshots/Release_mode/image%282%29.png)
- **n = 2^28**
  ![Release Mode n=2^28 Breakdown](screenshots/Release_mode/image%283%29.png)

</details>

---

## Demo Video

- **Demo Recording:** [`demo_run.mp4`](demo_run.mp4)
- **Alternative Link to Drive:** [`demo_run.mp4`](https://drive.google.com/file/d/1mLHka34pu41OoQA3K9DYdUJmhddLoPzH/view?usp=sharing)

---

## How to Build & Run

> **Repository Note:** Only the C and NASM x86-64 source files ([`sdot.c`](sdot.c) and [`sdot_asm.asm`](sdot_asm.asm)), benchmark logs, and demo recording are tracked in this repository (Visual Studio `.sln` / `.vcxproj` files are excluded via `.gitignore`).

### Prerequisites (Windows x64)
- **Visual Studio** (Desktop development with C++ / MSVC x64 toolset)
- **NASM** (Netwide Assembler) available in `PATH`

### Option 1: Build & Run via Visual Studio
1. Open Visual Studio and create a new **Empty Project (C++)** targeting the **`x64`** platform.
2. Add [`sdot.c`](sdot.c) and [`sdot_asm.asm`](sdot_asm.asm) to the project's **Source Files**.
3. Configure [`sdot_asm.asm`](sdot_asm.asm) with a Custom Build Tool (Right-click `sdot_asm.asm` → **Properties** → **General** → **Item Type: Custom Build Tool**):
   - **Command Line:** `nasm -f win64 "%(FullPath)" -o "$(IntDir)%(Filename).obj"`
   - **Outputs:** `$(IntDir)%(Filename).obj`
4. Select the **`x64`** platform and either **`Debug`** or **`Release`** configuration from the toolbar.
5. Build (`Ctrl+Shift+B`) and run (`Ctrl+F5`) to view the dot product results, correctness checks, and 20-run timing breakdown.

### Option 2: Build & Run via x64 Native Tools Command Prompt for VS
```bat
:: Assemble the x86-64 kernel
nasm -f win64 sdot_asm.asm -o sdot_asm.obj

:: Debug build
cl /Od /Zi sdot.c sdot_asm.obj /Fe:sdot_debug.exe
sdot_debug.exe

:: Release build
cl /O2 sdot.c sdot_asm.obj /Fe:sdot_release.exe
sdot_release.exe
```
