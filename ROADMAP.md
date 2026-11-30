# C++ Roadmap — from basics to writing your own GPU language

Built around the [metanit C++ tutorial](https://metanit.com/cpp/tutorial/) structure (a good free
Russian-language reference — use it as your "textbook" for Chapter 1), plus research on the
current (2026) state of GPU programming, threading, and GPU-language design.

Your background already covers more than you think: the `phils_model` ML-from-scratch work and
architecting `ocean` in C mean you understand *what* the machine does. What C++ adds is **control
over how** it does it. Keep that lens the whole way through.

---

## Chapter 1 — The language itself

Follow roughly the metanit chapter order. Below is the *essence* of each of your 5 points, with
pointers to the matching metanit chapters.

### 1. Basics: syntax, types, pointers

Metanit chapters 2–4 cover this completely:

- **Program structure, variables, I/O** (ch. 2): `main()`, `#include`, `std::cout` / `std::cin`,
  `using namespace std` (learn it, then stop using it at global scope).
- **Types** (ch. 2.3): `int`, `long`, `float`, `double`, `bool`, `char`, `unsigned` variants,
  `auto`. Unlike Python, every variable has a fixed size and lives in a fixed place. Learn
  `sizeof()` early — it's your window into memory.
- **Static typing and casts** (ch. 2.8): `static_cast`, implicit conversions, integer promotion.
  (You already have `basic_syntax/static_cast.cpp` — good.)
- **References** (ch. 2.15): `int& r = x;` — an alias, not a copy. Critical for functions and for
  understanding the whole language.
- **Pointers** (ch. 3, all of it): `int* p = &x;`, `*p`, pointer arithmetic, `nullptr`,
  pointers-to-arrays. This is *the* chapter that separates C++ from Python. Key mental model:
  **a pointer is a number that is a memory address.** Everything else in C++ is built on this.
- **Functions** (ch. 4): pass-by-value vs pass-by-reference, `const` parameters, function
  overloading, function pointers, splitting code into header (`.h`) and implementation (`.cpp`)
  files. Don't skip 4.7–4.8 (pointers/arrays in parameters) — it's where array-decay confusion
  gets resolved.

Practice: rewrite your `basic_syntax/` exercises using pointers and references; write a function
that swaps two ints via pointers, then via references, and print the addresses to *see* it.

### 2. Basic operations with data structures

Metanit chapter 9 (Containers). For a first pass, learn only these, in this order:

| Container | What it is | When to use |
|---|---|---|
| `std::vector<T>` | dynamic array, contiguous memory | default choice, ~90% of the time |
| `std::array<T, N>` | fixed-size array, zero overhead | size known at compile time |
| `std::map<K,V>` / `std::unordered_map<K,V>` | ordered tree / hash table | key→value lookup |
| `std::string` | vector of chars with extras | text (ch. 10) |
| `std::stack`, `std::queue` | adapters over other containers | algorithms |

For each: creation, `push_back` / `emplace_back`, iteration (`for (auto& x : v)`), `size()`,
`operator[]` vs `.at()`, and iterators (ch. 9.3). Then chapter 13 (Algorithms): `std::sort`,
`std::find`, `std::copy`, `std::count_if` with lambdas — this is the C++ equivalent of Python's
comprehensions + `sorted` + `filter`.

### 3. How data types are built and how they work

This is your strongest question and the real reason to learn C++. Answers to your examples:

- **Why Python `dict` is ~O(1)**: it's a hash table. `hash(key)` is computed, mapped to a bucket
  index (`hash % table_size`), and the item is stored/found there directly. In C++ that is exactly
  `std::unordered_map`. `std::map` is instead a red-black tree — O(log n), but sorted.
- **Arrays vs vectors**: `int a[10]` is a raw C array — a fixed block of contiguous memory,
  no size stored, no bounds checks, decays to a pointer. `std::vector` is a class holding
  `{pointer to heap memory, size, capacity}`; when it grows it allocates a bigger block (usually
  2x) and copies. So yes — your Rust intuition is right: Rust's `[T; N]` ≈ C's array /
  `std::array`, Rust's `Vec<T>` ≈ `std::vector`. `std::span` (ch. 9.14) ≈ Rust slices.
- **How to create your own array type — the `Tensor` idea**: this is exactly what operator
  overloading (metanit ch. 6.22–6.25) plus templates (ch. 8) are for. Sketch:

```cpp
template <typename T>
class Tensor {
    std::vector<T> data_;          // flat contiguous storage
    std::vector<size_t> shape_;    // e.g. {3, 4} for a 3x4 matrix
public:
    Tensor(std::initializer_list<size_t> shape) : shape_(shape) {
        size_t n = 1;
        for (size_t d : shape_) n *= d;
        data_.resize(n);
    }
    // row-major indexing: element [i][j] of a {rows, cols} tensor
    T& at(size_t i, size_t j) { return data_[i * shape_[1] + j]; }

    Tensor operator+(const Tensor& other) const;  // element-wise add
    Tensor matmul(const Tensor& other) const;     // your ML kernels live here
};
```

This is literally how `numpy.ndarray` and `torch.Tensor` are implemented underneath (flat buffer +
shape + strides). Building your own small `Tensor` class with `operator+`, `matmul`, and later
SIMD/multithreaded matmul is the single best capstone project for Chapter 1 — it forces you to
use memory layout, templates, operator overloading, RAII, and move semantics all at once.

- Also read metanit ch. 5 (dynamic memory, `unique_ptr` / `shared_ptr`) and ch. 11 (move
  semantics) — that's how your Tensor avoids copying megabytes on every operation.

### 4. OOP

Metanit chapter 6, in this priority order:

1. Classes, constructors/destructors, encapsulation (6.1–6.10) — the RAII foundation.
2. Operator overloading (6.22–6.25) — needed for Tensor.
3. Inheritance and virtual functions (6.13–6.21) — how polymorphism works via vtables
   (worth understanding the *mechanism*: each polymorphic object carries a hidden pointer to a
   table of function pointers).
4. Skip deep multiple-inheritance details for now — rare in modern code.

Modern C++ note: prefer composition over deep inheritance trees; Python-style deep class
hierarchies are an anti-pattern here.

### 5. Standard library — first look only

Just know these exist and roughly what they do:

- `<vector> <array> <map> <unordered_map> <string> <string_view> <span>`
- `<algorithm> <numeric>` — sort/find/accumulate
- `<memory>` — `unique_ptr`, `shared_ptr`
- `<iostream> <fstream> <format>` — I/O and `std::format` (C++20, like Python f-strings)
- `<optional>` — a value that may be absent (like Rust's `Option`)
- `<cmath> <numbers>` — math
- `<thread> <mutex> <atomic>` — see Chapter 2 of this roadmap

Reference site for everything: [en.cppreference.com](https://en.cppreference.com) — bookmark it,
it replaces every other reference.

**Capstone for Chapter 1:** your own `Tensor<T>` with matmul, tested against small hand-computed
matrices. You already wrote this in Python (`phils_model`) — now write it where *you* control
the memory.

---

## Chapter 2 — Hard level: talking to the machine

### 1. Computer science basics and why C++

**Memory hierarchy** — the single most important concept for optimization:

```
registers  (~0.3 ns)   →  L1 cache (~1 ns)  →  L2 (~4 ns)  →  L3 (~15 ns)
→  RAM (~100 ns)  →  SSD (~100 µs)  →  network (~ms)
```

A CPU doesn't read one byte from RAM — it pulls a whole **cache line** (64 bytes) into L1. So:

- Iterating a `std::vector` (contiguous) is fast; iterating a `std::list` (scattered nodes)
  is slow — same O(n), wildly different real time. This is *data-oriented design*.
- Loop order matters: row-major traversal of a matrix beats column-major by 10x+ because of
  cache lines and prefetching. You'll measure this yourself on your Tensor's matmul — transpose
  the loop order and benchmark. That experiment teaches more than any book.
- False sharing, alignment, `alignas(64)`, `[[likely]]`, branch prediction — later, but now you
  know the keywords.

**Why C++ and not Rust/Python for this:**

- Zero-cost abstractions: `std::vector` compiles to the same machine code as hand-written
  malloc/realloc; you pay only for what you use.
- Deterministic destruction (RAII) — resources freed exactly where scope ends, no GC pauses.
  This is why trading systems, game engines, browsers, databases, and *LLM inference engines*
  (llama.cpp, vLLM's kernels) are C/C++.
- Rust gives similar control but with a borrow checker enforcing safety at compile time; C++
  trusts you. For your goals (GPU languages, existing ML infrastructure) C++ is the right call —
  CUDA, OpenCL, Metal, and every ML framework's backend are C++ ecosystems.

**How C++ interacts with the computer itself:**

- **CPU**: everything compiles down to instructions; you influence the CPU via cache-aware data
  layout, SIMD intrinsics (`<immintrin.h>` — AVX2/NEON: process 8 floats in one instruction),
  and threads. Apple Silicon uses ARM NEON; x86 uses SSE/AVX. Your matmul's final form is SIMD +
  multithreaded + cache-blocked — exactly how BLAS libraries work.
- **Memory**: `malloc`/`new` ask the OS for pages; `mmap` maps files/devices into your address
  space; `mlock` pins pages; huge pages reduce TLB misses. You can even write to hardware
  registers via memory-mapped I/O on embedded systems — a pointer to a physical address *is*
  hardware control.
- **GPU**: via drivers exposing APIs — that's section 2 below.
- **OS**: system calls (`read`, `write`, `fork`, `epoll`/`kqueue`) — the boundary between your
  process and the kernel. Your REST-API dreams live here: `kqueue` (macOS) / `io_uring` (Linux).

### 2. GPU programming: OpenCL, CUDA, Metal

The core model is the same in all three: the GPU is a separate processor with its own memory;
you (1) copy data host→device, (2) launch thousands of tiny parallel "threads" (kernel), each
computing one element, (3) copy results back. Your `ocean` architecture instincts apply directly.

**CUDA** (NVIDIA only, ~2007–): the industry standard. Single source file, kernels marked
`__global__`, compiled by `nvcc`. Deepest tooling (Nsight profilers), libraries (cuBLAS,
cuDNN), and community. If you have an NVIDIA GPU, learn this first.

```cuda
__global__ void add(float* a, float* b, float* c, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;  // my global thread id
    if (i < n) c[i] = a[i] + b[i];
}
// host: cudaMalloc, cudaMemcpy(H2D), add<<<blocks, 256>>>(...), cudaMemcpy(D2H)
```

**OpenCL** (Khronos, vendor-neutral, 2008–): C API + C99-ish kernel language, runs on
NVIDIA/AMD/Intel/ARM. Why it "lost" despite being open:

- **Lowest-common-denominator design**: supporting every vendor meant the spec couldn't adopt
  vendor-specific features quickly; kernels ran fine everywhere but *fast* nowhere without
  per-vendor tuning.
- **Vendor neglect**: NVIDIA poured everything into CUDA and treated OpenCL as an afterthought;
  Apple deprecated OpenCL in macOS in 2018 in favor of Metal. Driver quality varied wildly.
- **Verbose boilerplate**: ~100 lines of C API setup for a "hello world" kernel vs CUDA's
  ~10. (OpenCL 3.0, 2020, added a cleaner C++-kernel path via [SYCL](https://www.khronos.org/sycl/),
  but momentum had already moved on. SPIR-V now acts as a shared IR across OpenCL/Vulkan/SYCL —
  see [this comparison](https://tillcode.com/sycl-vs-opencl-vs-vulkan-compute-cross-platform-gpu-api/).)
- Your instinct ("it failed because of proprietary drivers") is half the story — the other half
  is that openness without a vendor championing it loses to a closed ecosystem with 15 years of
  tooling investment.

```c
// OpenCL kernel — looks like CUDA, but launched through a C API with
// clCreateContext / clCreateCommandQueue / clEnqueueNDRangeKernel ceremony
__kernel void add(__global const float* a, __global const float* b,
                  __global float* c) {
    int i = get_global_id(0);
    c[i] = a[i] + b[i];
}
```

**Metal / Apple Silicon** (what *your* Mac has): Apple's GPU API since 2014, kernels in Metal
Shading Language (MSL — C++14-based). On Apple Silicon the GPU shares memory with the CPU
(**unified memory**) — no expensive copies, `MTLStorageModeShared` buffers are visible to both.
For compute you use the Metal Performance Shaders / Metal Compute API from Objective-C++ or Swift:

```metal
#include <metal_stdlib>
using namespace metal;
kernel void add(device const float* a, device const float* b,
                device float* c, uint i [[thread_position_in_grid]]) {
    c[i] = a[i] + b[i];
}
```

Practical path on your Mac: write Objective-C++ (`.mm` files) calling Metal from C++, or use
[`metal-cpp`](https://developer.apple.com/metal/cpp/) — Apple's official C++ binding, no
Objective-C needed. Since `ocean` is C, you already know the FFI style this requires.

Recommended order: **Metal first** (it's on your machine, unified memory is forgiving), then
CUDA concepts (they transfer 1:1 — thread/block/grid ↔ threadgroup/grid), then read OpenCL as
"the historical design lesson". Also look at **wgpu/WebGPU** and **Vulkan compute** as the modern
cross-platform heirs.

### 3. Compiler flags (clang + gcc)

You use clang on macOS (`clang++`, which is what `g++` aliases to there). The flags that matter:

```
clang++ -std=c++20 main.cpp -o main        # language standard — always set explicitly
-O0                                        # no optimization (debugging)
-O2                                        # the default "real" optimization level
-O3                                        # aggressive (vectorization, inlining)
-march=native                              # use YOUR CPU's instructions (AVX2/NEON) — huge for matmul
-g                                         # debug symbols (for lldb/gdb)
-Wall -Wextra -Werror                      # all warnings, warnings = errors — keep on always
-fsanitize=address,undefined               # ASan/UBSan: catch memory bugs at runtime — a superpower
-flto                                      # link-time optimization across files
-fopenmp                                   # OpenMP pragmas (#pragma omp parallel for) — free multithreading
```

Mental model: `-O2 -march=native` is where "C++ is fast" actually comes from — the compiler
inlines, vectorizes to SIMD, unrolls loops. Compare your Tensor matmul compiled `-O0` vs
`-O3 -march=native`; expect 10–50x. Then read the assembly (`clang++ -S -masm=intel`) — seeing
your loops become SIMD instructions is the "aha" moment of Chapter 2.

#### Bug-catching flags — your learning setup

No single flag catches everything; you stack three layers. This should be your default
**debug build** command while learning:

```bash
clang++ -std=c++20 -g -O1 \
  -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE \
  main.cpp -o main
```

(GCC/Linux equivalent: `g++` + `-D_GLIBCXX_DEBUG` instead of the `_LIBCPP_` flag, and you can
add `,leak` — on macOS leak detection is already built into ASan.)

What each layer catches:

1. **Warnings as errors** (`-Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow`) — bugs
   caught *before the program even runs*: unused variables, implicit narrowing
   (`int x = 3.7;`), signed/unsigned comparisons, shadowed variables, missing `break` in
   switch. `-Werror` turns every warning into a compile failure — painful for a week, then
   it permanently rewires how you write code. This is the habit.
2. **Debug-mode standard library** — catches the classic case you mentioned: indexing a
   `std::vector` out of bounds with `operator[]` (which is otherwise unchecked and silently
   UB). On macOS/Clang: `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE`
   (on older Apple Clang: `-D_LIBCPP_ENABLE_ASSERTIONS=1`). On GCC/Linux:
   `-D_GLIBCXX_DEBUG`. `v[100]` on a size-10 vector now aborts with a message instead of
   reading garbage. Also catches invalid iterator use, which sanitizers often miss.
3. **Sanitizers** (runtime instrumentation — the program checks itself as it runs):
   - `-fsanitize=address` (**ASan**) — out-of-bounds on *raw arrays and heap*, use-after-free,
     double-free, stack overflow. Prints the exact file:line of the bad access and the full
     call stack. Your out-of-bounds example: caught here.
   - `-fsanitize=undefined` (**UBSan**) — signed integer overflow, null/dangling pointer
     dereference, invalid casts, misaligned access, division by zero, out-of-bounds on raw
     C arrays at compile-known indices. C++ has a huge "undefined behavior" surface that
     normally fails *silently* — UBSan makes it loud.
   - `-fsanitize=thread` (**TSan**) — data races. **Cannot be combined with ASan** — use it
     as a separate build when you get to the threading chapter:
     `clang++ -fsanitize=thread -g -O1 ...`
   - `-fno-omit-frame-pointer` — keeps stack traces readable so sanitizer reports show clean
     call stacks.

Important limits (so you trust the tool correctly):

- Sanitizers only see bugs on **code paths that actually execute** — they're runtime checkers,
  not proofs. You still need to exercise your code (tests, edge cases: empty vector, n=0,
  n=1, huge n).
- They cost ~2x speed and memory — never use them for benchmarking; that's what the separate
  `-O3 -march=native` release build is for.
- Raw-array out-of-bounds where the compiler can prove it at compile time is caught by UBSan;
  runtime-computed indices through ASan; `std::vector::operator[]` through the hardening mode.
  Together they cover essentially all everyday memory mistakes.

#### Habits worth building from day one

- **Two builds, always**: `make debug` (the flags above) and `make release`
  (`-O3 -march=native -DNDEBUG`). Never benchmark a debug build, never ship a sanitizer build.
- **Read the sanitizer output fully** — the first line tells you *what* happened, the stack
  trace tells you *where*, and "allocated by thread T0 here" tells you *who owns the memory*.
  Learning to read these reports is a skill that transfers to production incident debugging.
- **`lldb` alongside sanitizers**: when a sanitizer aborts, run under `lldb` and inspect the
  state at the abort point (`run`, then `bt`, `frame variable`).
- **Warnings are free code review** — treat every new warning as a bug you haven't hit yet.
- **Small compile-run cycles** — C++ punishes writing 200 lines before compiling. Compile
  after every function.
- **Prefer the checked API while learning**: `v.at(i)` instead of `v[i]` throws
  `std::out_of_range` even in release builds — use it until indexing discipline is automatic,
  then switch to `operator[]` for speed where profiling justifies it.

### 4. Threads: pthreads, std::thread, fibers, and rolling your own

Levels of the stack, bottom to top:

1. **OS threads** — kernel-scheduled, ~1–2 MB stack each, context switch costs ~1–5 µs via a
   syscall. On POSIX systems the API is **pthreads** (`pthread_create`, `pthread_mutex_lock`…);
   on Windows it's a different API entirely. `std::thread` (C++11) is a thin portable wrapper
   over pthreads/Win32 — **use `std::thread` in your code, know pthreads exists underneath.**
   ```cpp
   #include <thread>
   std::thread t([]{ heavy_work(); });
   t.join();
   ```
2. **Synchronization** — `std::mutex`, `std::lock_guard`, `std::atomic<T>`, condition variables.
   Learn the classic bugs by making them: data race, deadlock, false sharing.
3. **Thread pools** — never create a thread per request in a server; keep N workers (N ≈ CPU
   cores) pulling tasks from a queue. This is the core of every REST server and inference server.
   Build one as an exercise: `std::vector<std::thread>` + a locked task queue + condition variable.
4. **Fibers / green threads / coroutines** — *user-space* threads: the kernel doesn't know they
   exist, switching happens in ~100 ns in userspace (just swap registers + stack pointer), you
   can have millions. Difference from OS threads: **cooperative** — a fiber runs until it
   voluntarily yields; no preemption. This is how Go (goroutines), Erlang, and high-performance
   servers (nginx, Boost.Asio stacks) scale to 100k+ connections: one OS thread juggles thousands
   of fibers, doing a syscall-free switch whenever one blocks on I/O.
   - **C++20 coroutines** (`co_await`, `co_yield`) are *stackless* coroutines — the compiler
     turns your function into a resumable state machine on the heap. Zero-overhead, but you can
     only suspend inside the coroutine itself. Libraries: [cppcoro](https://github.com/andrewssobral/cppcoro)-style,
     Boost.Asio's `co_await` support.
   - **Stackful coroutines / fibers** (Boost.Fiber, `ucontext` on POSIX, assembly context
     switch): full separate stacks, can suspend anywhere, cost a small stack each.
   - A C++26 fibers proposal exists ([discussion](https://stackoverflow.com/questions/78096398/))
     but for now it's library territory.
5. **Roll your own** — the exercise you asked for, and it *is* doable in ~100 lines:
   a minimal fiber library = save CPU registers (a few lines of asm or `ucontext.h`'s
   `getcontext/swapcontext`), switch stack pointers, jump. Reading list: the classic
   ["Fibers under the magnifying glass"](https://graphitemaster.github.io/fibers/) and
   boost::context source. Writing one teaches you *exactly* what a context switch is — after
   that, all threading abstractions become transparent.

For your LLM-hosting / REST goals the practical stack is: `std::thread` pool + lock-free or
mutexed queues + async I/O (`kqueue`/`io_uring`) — optionally wrapped in C++20 coroutines.
Study [llama.cpp](https://github.com/ggml-org/llama.cpp)'s server and threadpool code — it's
exactly this, in readable C/C++, running on your Mac.

### 5. What you forgot (worth adding to Chapter 2)

- **CMake** — the build system everything uses; learn the basics early, it gates all real projects.
- **The debugger**: `lldb` (macOS) — breakpoints, watchpoints, `thread backtrace`. Non-negotiable
  at this level.
- **Profiling**: `perf` (Linux), Instruments (macOS), `valgrind --tool=cachegrind` — optimize
  only what's measured.
- **SIMD intrinsics** and **cache-blocking (tiling)** — the two techniques that make matmul fast.
- **Networking basics**: sockets, `epoll`/`kqueue`, HTTP parsing — for the REST server goal.
- **Git for C++ projects** + reading big C++ codebases (llama.cpp, ClickHouse) as a skill itself.

---

## Chapter 3 — The hardest part: designing a new GPU language

First, an honest framing: **yes, it is possible** — and people do it — but the closed-driver
problem shapes *where* your language can live.

**Why closed drivers aren't a wall**: you don't need the driver's source. Every GPU vendor ships
a *user-space driver* that accepts compiled kernels. Your language is a **compiler that emits
what existing drivers already accept**. The real targets:

| Backend | What your compiler emits | Status |
|---|---|---|
| NVIDIA | PTX assembly or SASS via NVVM/LLVM | fully documented, stable |
| Any (via Vulkan) | SPIR-V binary | open Khronos standard |
| Any (via OpenCL) | SPIR-V or OpenCL C | open, but see Ch.2 §2 |
| Apple | Metal Shading Language source or AIR (LLVM bitcode) | documented enough; `metal-cpp` |
| AMD | HSACO/LLVM AMDGPU backend | open-source driver (ROCm) |

So a new language = **frontend (parse your syntax) → IR → LLVM → emit PTX/SPIR-V/MSL → hand to
the vendor driver**. The driver stays closed and untouched.

**Precedents — study these, they are your real teachers:**

- **CUDA itself** — a C++ dialect compiled through LLVM (NVCC's frontend is clang).
- **Triton** (OpenAI) — a Python-embedded DSL; you write tile-based kernels, its compiler does
  blocking/vectorization for you. Proof that a small language + smart compiler beats raw CUDA
  for most ML kernels. ([Triton vs CUDA](https://www.technolynx.com/post/triton-vs-cuda/))
- **Mojo** (Modular) — a Python-superset systems language targeting CPUs and GPUs through MLIR;
  the most ambitious "post-CUDA" attempt. ([overview](https://www.gankinterview.cn/en/blog/post-cuda-era-under-nvidias-dominance-do-the-mojo-language-and-triton-compiler-s))
- **Halide** — the *idea* that matters most for you: separate the **algorithm** (what to compute)
  from the **schedule** (how to lay it out: tiling, vectorization, parallelization). The compiler
  searches schedules. This is a genuinely better idea than OpenCL's model.
- **SYCL / oneAPI** — single-source C++ where kernels are lambdas in normal C++.
- **WGSL** (WebGPU's shading language) — a from-scratch modern GPU language design; read its
  spec as a "how to design a GPU language in 2020s" document.
- **F*** / Futhark / Dex — research languages proving you can compile high-level functional code
  to fast GPU kernels.

**What your language would need to beat OpenCL at** (the design brief):

1. Single-source (host + kernel in one file) — OpenCL's two-language split was its UX killer.
2. Safe memory model by default (bounds, lifetimes) — OpenCL is raw C.
3. A scheduling/tiling layer the compiler optimizes, à la Halide/Triton.
4. Emit SPIR-V + MSL + PTX from day one (LLVM gives you all three nearly for free).
5. Zero-cost interop with C++ (call existing BLAS/ML code).

**Realistic path for you:**

1. Finish Chapters 1–2 (especially: templates, move semantics, threads, Metal, LLVM basics).
2. Learn **compiler construction**: the ["Crafting Interpreters"](https://craftinginterpreters.com/)
   book (write a small language first — a CPU one), then LLVM's
   [Kaleidoscope tutorial](https://llvm.org/docs/tutorial/) (JIT compiler in C++, ~2k lines).
3. Write a tiny DSL that compiles to Metal compute kernels on your Mac — e.g. a language where
   `c = a .* b` over arrays becomes a Metal kernel automatically. This is a real, achievable
   project and a direct ancestor of what you want.
4. Then scale the ambition: LLVM IR → multiple backends, scheduling, type system.

The `ocean` experience transfers directly: you already proved you can hold a compiler-shaped
architecture in your head. The missing piece is purely implementation knowledge — parsing, IRs,
LLVM — all learnable.

---

## Suggested timeline (part-time, self-paced)

| Phase | Focus | Deliverable |
|---|---|---|
| 1–2 months | Ch.1 §§1–2: syntax, pointers, containers (metanit ch. 2–5, 9–10) | exercises in `basic_syntax/` grown into small programs |
| 2–3 months | Ch.1 §§3–4: OOP, templates, move semantics (metanit ch. 6, 8, 11) | `Tensor<T>` class with matmul |
| 1 month | Ch.1 §5 + algorithms + exceptions + RAII idioms | Tensor + tests + `std::format` CLI |
| 2–3 months | Ch.2: cache experiments, `-O3 -march=native`, SIMD, threads, thread pool | benchmarked parallel matmul; a thread-pool HTTP server skeleton |
| 2–3 months | Ch.2 §2: Metal compute on your Mac, then CUDA concepts | element-wise ops + matmul running on your GPU |
| ongoing | Ch.3: Crafting Interpreters → Kaleidoscope → toy kernel DSL → metal | a language that compiles to Metal |

Sources: [metanit C++ tutorial](https://metanit.com/cpp/tutorial/) ·
[en.cppreference.com](https://en.cppreference.com) ·
[Tillcode GPU API comparison](https://tillcode.com/sycl-vs-opencl-vs-vulkan-compute-cross-platform-gpu-api/) ·
[CUDA vs OpenCL 2026](https://www.aestechno.com/en/cuda-vs-opencl-embedded-project-2026/) ·
[OpenCL vs CUDA](https://www.thundercompute.com/blog/opencl-vs-cuda) ·
[C++20 coroutines vs fibers](https://stackoverflow.com/questions/78096398/) ·
[C++20 coroutines explained](https://cppatlas.com/topics/coroutines) ·
[Triton vs CUDA](https://www.technolynx.com/post/triton-vs-cuda/) ·
[Post-CUDA era: Mojo & Triton](https://www.gankinterview.cn/en/blog/post-cuda-era-under-nvidias-dominance-do-the-mojo-language-and-triton-compiler-s)
