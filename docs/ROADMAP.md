# C++ Roadmap — от основ до написания собственного GPU language

Построено вокруг структуры [metanit C++ tutorial](https://metanit.com/cpp/tutorial/) (хороший бесплатный русскоязычный справочник — используй его как «учебник» для Главы 1), плюс исследования текущего (2026) состояния GPU programming, threading и проектирования GPU-language.

Твой бэкграунд уже покрывает больше, чем ты думаешь: работа над `phils_model` ML-from-scratch и архитектурой `ocean` на C означают, что ты понимаешь, *что* делает машина. C++ добавляет **контроль над тем, как** она это делает. Держи этот ракурс на всём пути.

---

## Глава 1 — Сам язык

Следуй примерно порядку глав metanit. Ниже — *суть* каждого из твоих 5 пунктов с указателями на соответствующие главы metanit.

### 1. Основы: синтаксис, типы, указатели

`basics/syntax/all_syntax_for_beginners.cpp`

Главы 2–4 metanit полностью покрывают это:

- **Структура программы, переменные, I/O** (гл. 2): `main()`, `#include`, `std::cout` / `std::cin`, `using namespace std` (изучи это, а потом перестань использовать в global scope).
- **Типы** (гл. 2.3): `int`, `long`, `float`, `double`, `bool`, `char`, `unsigned`-варианты, `auto`. В отличие от Python, каждая переменная имеет фиксированный размер и живёт в фиксированном месте. Изучи `sizeof()` пораньше — это твоё окно в память.
- **Статическая типизация и casts** (гл. 2.8): `static_cast`, неявные преобразования, integer promotion. (У тебя уже есть `basic_syntax/static_cast.cpp` — хорошо.)
- **References** (гл. 2.15): `int& r = x;` — alias, не copy. Критично для функций и для понимания всего языка.
- **Pointers** (гл. 3, вся): `int* p = &x;`, `*p`, pointer arithmetic, `nullptr`, pointers-to-arrays. Это *та самая* глава, которая отделяет C++ от Python. Ключевая mental model: **pointer — это число, являющееся адресом памяти.** Всё остальное в C++ строится на этом.
- **Functions** (гл. 4): pass-by-value vs pass-by-reference, `const`-параметры, function overloading, function pointers, разделение кода на header (`.h`) и implementation (`.cpp`) файлы. Не пропускай 4.7–4.8 (pointers/arrays в параметрах) — именно там разрешается путаница с array-decay.

Практика: перепиши свои упражнения из `basic_syntax/`, используя pointers и references; напиши функцию, которая меняет местами два int через pointers, затем через references, и напечатай адреса, чтобы *увидеть* это.

### 2. Базовые операции со структурами данных

`basics/containers/containers.cpp`

Глава 9 metanit (Containers). Для первого прохода выучи только эти, в таком порядке:

| Контейнер | Что это | Когда использовать |
|---|---|---|
| `std::vector<T>` | динамический массив, contiguous memory | выбор по умолчанию, ~90% времени |
| `std::array<T, N>` | массив фиксированного размера, zero overhead | размер известен на этапе компиляции |
| `std::map<K,V>` / `std::unordered_map<K,V>` | упорядоченное дерево / hash table | поиск key→value |
| `std::string` | vector из chars с доп. возможностями | текст (гл. 10) |
| `std::stack`, `std::queue` | адаптеры над другими контейнерами | алгоритмы |

Для каждого: создание, `push_back` / `emplace_back`, итерация (`for (auto& x : v)`), `size()`, `operator[]` vs `.at()`, и iterators (гл. 9.3). Затем глава 13 (Algorithms): `std::sort`, `std::find`, `std::copy`, `std::count_if` с lambdas — это C++-эквивалент Python-овских comprehensions + `sorted` + `filter`.

> **📌 ЗАКРЕПЛЁННАЯ ЗАДАЧА (первая серьёзная, после прохода контейнеров):**
> написать собственный контейнер — аналог Python `list`/`collections.deque` с методами
> `push_left()` и `push_right()`, работающими за O(1) (amortized). Продумать memory layout
> самостоятельно (варианты: circular buffer, chunked/deque-подобная структура, вектор с
> «запасом» слева). Сравнить по производительности со `std::deque` и `std::vector`.
> Референс — то, как устроен `std::deque` (см. `basics/containers/containers.cpp`, функция
> `deque_syntax`), и CPython `collections/dequeobject.c`.

### 3. Как устроены типы данных и как они работают

Это твой самый сильный вопрос и настоящая причина учить C++. Ответы на твои примеры:

- **Почему Python `dict` имеет ~O(1)**: это hash table. Вычисляется `hash(key)`, отображается в индекс bucket (`hash % table_size`), и элемент сохраняется/находится там напрямую. В C++ это ровно `std::unordered_map`. `std::map` — это вместо этого red-black tree — O(log n), но отсортированное.
- **Arrays vs vectors**: `int a[10]` — это raw C array, фиксированный блок contiguous memory, размер не хранится, bounds checks нет, decays to a pointer. `std::vector` — это класс, хранящий `{pointer to heap memory, size, capacity}`; когда он растёт, он выделяет больший блок (обычно 2x) и копирует. Так что да — твоя Rust-интуиция верна: Rust-овский `[T; N]` ≈ C-шный array / `std::array`, Rust-овский `Vec<T>` ≈ `std::vector`. `std::span` (гл. 9.14) ≈ Rust slices.
- **Как создать свой собственный array type — идея `Tensor`**: это ровно то, для чего нужны operator overloading (metanit гл. 6.22–6.25) плюс templates (гл. 8). Набросок:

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

Именно так `numpy.ndarray` и `torch.Tensor` реализованы под капотом (flat buffer + shape + strides). Создание собственного небольшого класса `Tensor` с `operator+`, `matmul` и позже SIMD/multithreaded matmul — это лучший capstone-проект для Главы 1: он заставляет тебя использовать memory layout, templates, operator overloading, RAII и move semantics всё сразу.

- Также прочитай metanit гл. 5 (dynamic memory, `unique_ptr` / `shared_ptr`) и гл. 11 (move semantics) — именно так твой Tensor избегает копирования мегабайтов на каждой операции.

### 4. OOP

Глава 6 metanit, в таком порядке приоритета:

1. Classes, constructors/destructors, encapsulation (6.1–6.10) — фундамент RAII.
2. Operator overloading (6.22–6.25) — нужно для Tensor.
3. Inheritance и virtual functions (6.13–6.21) — как работает polymorphism через vtables (стоит понимать *механизм*: каждый polymorphic object несёт скрытый pointer на таблицу function pointers).
4. Пока пропусти глубокие детали multiple inheritance — редкость в современном коде.

Замечание про Modern C++: предпочитай composition глубоким деревьям inheritance; глубокие class hierarchies в стиле Python здесь anti-pattern.

### 5. Standard library — только первый взгляд

Просто знай, что они существуют и примерно что делают:

- `<vector> <array> <map> <unordered_map> <string> <string_view> <span>`
- `<algorithm> <numeric>` — sort/find/accumulate
- `<memory>` — `unique_ptr`, `shared_ptr`
- `<iostream> <fstream> <format>` — I/O и `std::format` (C++20, как Python f-strings)
- `<optional>` — значение, которое может отсутствовать (как Rust-овский `Option`)
- `<cmath> <numbers>` — математика
- `<thread> <mutex> <atomic>` — см. Главу 2 этого roadmap

Справочный сайт для всего: [en.cppreference.com](https://en.cppreference.com) — добавь в закладки, он заменяет любой другой справочник.

**Capstone для Главы 1:** твой собственный `Tensor<T>` с matmul, протестированный на маленьких вручную посчитанных матрицах. Ты уже писал это на Python (`phils_model`) — теперь напиши там, где *ты* контролируешь память.

---

## Глава 2 — Сложный уровень: разговор с машиной

### 1. Основы computer science и почему C++

**Memory hierarchy** — самый важный концепт для оптимизации:

```
registers  (~0.3 ns)   →  L1 cache (~1 ns)  →  L2 (~4 ns)  →  L3 (~15 ns)
→  RAM (~100 ns)  →  SSD (~100 µs)  →  network (~ms)
```

CPU не читает один байт из RAM — он подтягивает целую **cache line** (64 байта) в L1. Поэтому:

- Итерация по `std::vector` (contiguous) быстрая; итерация по `std::list` (scattered nodes) медленная — та же O(n), но совершенно разное реальное время. Это *data-oriented design*.
- Порядок циклов важен: row-major traversal матрицы обгоняет column-major в 10x+ из-за cache lines и prefetching. Ты сам это измеришь на matmul своего Tensor — транспонируй порядок циклов и сделай benchmark. Этот эксперимент учит большему, чем любая книга.
- False sharing, alignment, `alignas(64)`, `[[likely]]`, branch prediction — позже, но теперь ты знаешь эти keywords.

**Почему C++, а не Rust/Python для этого:**

- Zero-cost abstractions: `std::vector` компилируется в тот же machine code, что и написанные руками malloc/realloc; ты платишь только за то, что используешь.
- Deterministic destruction (RAII) — ресурсы освобождаются ровно там, где заканчивается scope, без GC pauses. Именно поэтому trading systems, game engines, браузеры, базы данных и *LLM inference engines* (llama.cpp, kernels vLLM) — это C/C++.
- Rust даёт похожий контроль, но с borrow checker, который обеспечивает safety на этапе компиляции; C++ доверяет тебе. Для твоих целей (GPU languages, существующая ML infrastructure) C++ — правильный выбор: CUDA, OpenCL, Metal и backend каждого ML framework — это C++-экосистемы.

**Как C++ взаимодействует с самим компьютером:**

- **CPU**: всё компилируется в инструкции; ты влияешь на CPU через cache-aware data layout, SIMD intrinsics (`<immintrin.h>` — AVX2/NEON: обрабатывай 8 floats одной инструкцией) и threads. Apple Silicon использует ARM NEON; x86 использует SSE/AVX. Финальная форма твоего matmul — SIMD + multithreaded + cache-blocked — именно так работают BLAS libraries.
- **Memory**: `malloc`/`new` просят у OS pages; `mmap` отображает файлы/устройства в твоё address space; `mlock` пинит pages; huge pages уменьшают TLB misses. Ты даже можешь писать в hardware registers через memory-mapped I/O на embedded systems — pointer на физический адрес *и есть* hardware control.
- **GPU**: через драйверы, предоставляющие APIs — это раздел 2 ниже.
- **OS**: system calls (`read`, `write`, `fork`, `epoll`/`kqueue`) — граница между твоим процессом и kernel. Твои мечты о REST-API живут здесь: `kqueue` (macOS) / `io_uring` (Linux).

### 2. GPU programming: OpenCL, CUDA, Metal

Core model одинаков во всех трёх: GPU — отдельный процессор со своей памятью; ты (1) копируешь данные host→device, (2) запускаешь тысячи крошечных параллельных «threads» (kernel), каждый вычисляет один элемент, (3) копируешь результаты обратно. Твои архитектурные инстинкты из `ocean` применимы напрямую.

**CUDA** (только NVIDIA, ~2007–): индустриальный стандарт. Один source file, kernels помечены `__global__`, компилируются `nvcc`. Самые глубокие tooling (Nsight profilers), libraries (cuBLAS, cuDNN) и community. Если у тебя есть NVIDIA GPU, учи это первым.

```cuda
__global__ void add(float* a, float* b, float* c, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;  // my global thread id
    if (i < n) c[i] = a[i] + b[i];
}
// host: cudaMalloc, cudaMemcpy(H2D), add<<<blocks, 256>>>(...), cudaMemcpy(D2H)
```

**OpenCL** (Khronos, vendor-neutral, 2008–): C API + kernel language в духе C99, работает на NVIDIA/AMD/Intel/ARM. Почему он «проиграл», несмотря на открытость:

- **Lowest-common-denominator design**: поддержка каждого vendor означала, что spec не мог быстро принимать vendor-specific features; kernels работали нормально везде, но *быстро* — нигде без per-vendor tuning.
- **Vendor neglect**: NVIDIA вкладывала всё в CUDA и относилась к OpenCL как к afterthought; Apple deprecated OpenCL в macOS в 2018 в пользу Metal. Качество драйверов сильно различалось.
- **Verbose boilerplate**: ~100 строк настройки C API для «hello world» kernel против ~10 у CUDA. (OpenCL 3.0, 2020, добавил более чистый C++-kernel path через [SYCL](https://www.khronos.org/sycl/), но momentum уже ушёл. SPIR-V теперь действует как общий IR across OpenCL/Vulkan/SYCL — см. [это сравнение](https://tillcode.com/sycl-vs-opencl-vs-vulkan-compute-cross-platform-gpu-api/).)
- Твой инстинкт («он провалился из-за proprietary drivers») — половина истории; другая половина в том, что открытость без vendor, который её продвигает, проигрывает закрытой экосистеме с 15 годами инвестиций в tooling.

```c
// OpenCL kernel — looks like CUDA, but launched through a C API with
// clCreateContext / clCreateCommandQueue / clEnqueueNDRangeKernel ceremony
__kernel void add(__global const float* a, __global const float* b,
                  __global float* c) {
    int i = get_global_id(0);
    c[i] = a[i] + b[i];
}
```

**Metal / Apple Silicon** (то, что есть на *твоём* Mac): GPU API Apple с 2014, kernels на Metal Shading Language (MSL — на основе C++14). На Apple Silicon GPU делит память с CPU (**unified memory**) — никаких дорогих копирований, `MTLStorageModeShared` buffers видны обоим. Для compute ты используешь Metal Performance Shaders / Metal Compute API из Objective-C++ или Swift:

```metal
#include <metal_stdlib>
using namespace metal;
kernel void add(device const float* a, device const float* b,
                device float* c, uint i [[thread_position_in_grid]]) {
    c[i] = a[i] + b[i];
}
```

Практический путь на твоём Mac: пиши Objective-C++ (`.mm` файлы), вызывая Metal из C++, или используй [`metal-cpp`](https://developer.apple.com/metal/cpp/) — официальный C++ binding от Apple, без необходимости в Objective-C. Поскольку `ocean` — это C, ты уже знаешь стиль FFI, который для этого нужен.

Рекомендуемый порядок: **Metal first** (он на твоей машине, unified memory прощает многое), затем концепции CUDA (они переносятся 1:1 — thread/block/grid ↔ threadgroup/grid), затем читай OpenCL как «исторический design lesson». Также посмотри на **wgpu/WebGPU** и **Vulkan compute** как современных кросс-платформенных наследников.

### 3. Флаги компилятора (clang + gcc)

На macOS ты используешь clang (`clang++`, в который там алиасится `g++`). Флаги, которые важны:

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

Mental model: `-O2 -march=native` — вот откуда на самом деле берётся «C++ быстрый»: компилятор инлайнит, векторизует в SIMD, разворачивает циклы. Сравни свой Tensor matmul, скомпилированный `-O0` vs `-O3 -march=native`; ожидай 10–50x. Затем прочитай assembly (`clang++ -S -masm=intel`) — увидеть, как твои циклы превращаются в SIMD-инструкции, и есть «aha»-момент Главы 2.

#### Флаги для отлова багов — твоя учебная настройка

Ни один флаг не ловит всё; ты складываешь три слоя. Это должна быть твоя дефолтная команда **debug build**, пока учишься:

```bash
clang++ -std=c++20 -g -O1 \
  -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE \
  main.cpp -o main
```

(GCC/Linux-эквивалент: `g++` + `-D_GLIBCXX_DEBUG` вместо флага `_LIBCPP_`, и можно добавить `,leak` — на macOS leak detection уже встроен в ASan.)

Что ловит каждый слой:

1. **Warnings as errors** (`-Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow`) — баги, пойманные *до того, как программа вообще запустится*: неиспользуемые переменные, неявное сужение (`int x = 3.7;`), signed/unsigned comparisons, shadowed variables, отсутствующий `break` в switch. `-Werror` превращает каждое warning в ошибку компиляции — больно первую неделю, потом это навсегда перестраивает то, как ты пишешь код. Это привычка.
2. **Debug-mode standard library** — ловит классический случай, который ты упомянул: индексация `std::vector` за границы через `operator[]` (который иначе не проверяется и молча даёт UB). На macOS/Clang: `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE` (на старом Apple Clang: `-D_LIBCPP_ENABLE_ASSERTIONS=1`). На GCC/Linux: `-D_GLIBCXX_DEBUG`. `v[100]` на vector размера 10 теперь abort-ится с сообщением вместо чтения мусора. Также ловит invalid iterator use, которое sanitizers часто пропускают.
3. **Sanitizers** (runtime instrumentation — программа проверяет себя, пока работает):
   - `-fsanitize=address` (**ASan**) — out-of-bounds на *raw arrays и heap*, use-after-free, double-free, stack overflow. Печатает точный file:line плохого доступа и полный call stack. Твой пример с out-of-bounds: ловится здесь.
   - `-fsanitize=undefined` (**UBSan**) — signed integer overflow, null/dangling pointer dereference, invalid casts, misaligned access, division by zero, out-of-bounds на raw C arrays при compile-known indices. У C++ огромная поверхность «undefined behavior», которая обычно падает *молча* — UBSan делает это громким.
   - `-fsanitize=thread` (**TSan**) — data races. **Нельзя комбинировать с ASan** — используй как отдельный build, когда дойдёшь до главы про threading: `clang++ -fsanitize=thread -g -O1 ...`
   - `-fno-omit-frame-pointer` — сохраняет stack traces читаемыми, чтобы sanitizer reports показывали чистые call stacks.

Важные ограничения (чтобы ты правильно доверял инструменту):

- Sanitizers видят баги только на **code paths, которые реально выполняются** — это runtime checkers, не доказательства. Тебе всё ещё нужно прогонять код (тесты, edge cases: пустой vector, n=0, n=1, огромный n).
- Они стоят ~2x скорости и памяти — никогда не используй их для benchmarking; для этого есть отдельный release build с `-O3 -march=native`.
- Out-of-bounds на raw array, где компилятор может доказать это на этапе компиляции, ловится UBSan; runtime-computed indices — через ASan; `std::vector::operator[]` — через hardening mode. Вместе они покрывают практически все повседневные ошибки с памятью.

#### Привычки, которые стоит строить с первого дня

- **Всегда два build-а**: `make debug` (флаги выше) и `make release` (`-O3 -march=native -DNDEBUG`). Никогда не бенчмаркай debug build, никогда не шипь sanitizer build.
- **Читай вывод sanitizer полностью** — первая строка говорит, *что* случилось, stack trace говорит *где*, а «allocated by thread T0 here» говорит, *кто владеет памятью*. Умение читать эти отчёты — навык, который переносится в debugging production-инцидентов.
- **`lldb` вместе с sanitizers**: когда sanitizer abort-ится, запусти под `lldb` и посмотри состояние в точке abort (`run`, затем `bt`, `frame variable`).
- **Warnings — это бесплатный code review** — относись к каждому новому warning как к багу, который ты ещё не встретил.
- **Маленькие циклы compile-run** — C++ наказывает за написание 200 строк до компиляции. Компилируй после каждой функции.
- **Пока учишься, предпочитай checked API**: `v.at(i)` вместо `v[i]` бросает `std::out_of_range` даже в release builds — используй это, пока дисциплина индексации не станет автоматической, затем переходи на `operator[]` для скорости там, где это оправдано profiling-ом.

### 4. Threads: pthreads, std::thread, fibers и собственные реализации

Уровни стека, снизу вверх:

1. **OS threads** — kernel-scheduled, ~1–2 MB stack каждая, context switch стоит ~1–5 µs через syscall. На POSIX-системах API — это **pthreads** (`pthread_create`, `pthread_mutex_lock`…); на Windows это совсем другой API. `std::thread` (C++11) — тонкая portable-обёртка над pthreads/Win32 — **используй `std::thread` в своём коде, знай, что под ним pthreads.**
   ```cpp
   #include <thread>
   std::thread t([]{ heavy_work(); });
   t.join();
   ```
2. **Synchronization** — `std::mutex`, `std::lock_guard`, `std::atomic<T>`, condition variables. Изучай классические баги, делая их: data race, deadlock, false sharing.
3. **Thread pools** — никогда не создавай thread на каждый request в сервере; держи N workers (N ≈ CPU cores), тянущих задачи из queue. Это ядро каждого REST server и inference server. Построй один как упражнение: `std::vector<std::thread>` + locked task queue + condition variable.
4. **Fibers / green threads / coroutines** — *user-space* threads: kernel не знает, что они существуют, переключение происходит за ~100 ns в userspace (просто swap registers + stack pointer), у тебя их могут быть миллионы. Отличие от OS threads: **cooperative** — fiber работает, пока добровольно не yield-ит; без preemption. Именно так Go (goroutines), Erlang и высокопроизводительные серверы (nginx, стеки Boost.Asio) масштабируются до 100k+ connections: один OS thread жонглирует тысячами fibers, делая syscall-free switch всякий раз, когда одна блокируется на I/O.
   - **C++20 coroutines** (`co_await`, `co_yield`) — это *stackless* coroutines — компилятор превращает твою функцию в resumable state machine на heap. Zero-overhead, но suspend можно только внутри самой coroutine. Libraries: в стиле [cppcoro](https://github.com/andrewssobral/cppcoro), поддержка `co_await` в Boost.Asio.
   - **Stackful coroutines / fibers** (Boost.Fiber, `ucontext` на POSIX, assembly context switch): полноценные отдельные стеки, можно suspend где угодно, ценой небольшого стека на каждую.
   - Существует proposal для C++26 fibers ([обсуждение](https://stackoverflow.com/questions/78096398/)), но пока это territory библиотек.
5. **Сделай сам** — упражнение, о котором ты просил, и оно *реально* выполнимо за ~100 строк: минимальная fiber library = сохранить CPU registers (несколько строк asm или `getcontext/swapcontext` из `ucontext.h`), переключить stack pointers, jump. Reading list: классическая ["Fibers under the magnifying glass"](https://graphitemaster.github.io/fibers/) и исходники boost::context. Написание своей учит тебя *точно*, что такое context switch — после этого все threading abstractions становятся прозрачными.

Для твоих целей LLM-hosting / REST практический стек такой: `std::thread` pool + lock-free или mutexed queues + async I/O (`kqueue`/`io_uring`) — опционально обёрнутые в C++20 coroutines. Изучи server и threadpool код [llama.cpp](https://github.com/ggml-org/llama.cpp) — это ровно то же самое, на читаемом C/C++, работающее на твоём Mac.

### 5. Что ты забыл (стоит добавить в Главу 2)

- **CMake** — build system, которую используют все; изучи основы пораньше, она открывает путь ко всем реальным проектам.
- **Debugger**: `lldb` (macOS) — breakpoints, watchpoints, `thread backtrace`. На этом уровне без него нельзя.
- **Profiling**: `perf` (Linux), Instruments (macOS), `valgrind --tool=cachegrind` — оптимизируй только то, что измерено.
- **SIMD intrinsics** и **cache-blocking (tiling)** — две техники, которые делают matmul быстрым.
- **Основы networking**: sockets, `epoll`/`kqueue`, HTTP parsing — для цели с REST server.
- **Git для C++-проектов** + чтение больших C++ codebases (llama.cpp, ClickHouse) как отдельный навык.

---

## Глава 3 — Самая сложная часть: проектирование нового GPU language

Сначала честная формулировка: **да, это возможно** — и люди это делают — но проблема closed drivers определяет, *где* может жить твой язык.

**Почему closed drivers — не стена**: тебе не нужен исходник драйвера. Каждый GPU vendor поставляет *user-space driver*, который принимает скомпилированные kernels. Твой язык — это **компилятор, который эмитит то, что существующие драйверы уже принимают**. Реальные цели:

| Backend | Что эмитит твой компилятор | Статус |
|---|---|---|
| NVIDIA | PTX assembly или SASS через NVVM/LLVM | полностью документировано, стабильно |
| Any (via Vulkan) | SPIR-V binary | открытый стандарт Khronos |
| Any (via OpenCL) | SPIR-V или OpenCL C | открыто, но см. Гл.2 §2 |
| Apple | Metal Shading Language source или AIR (LLVM bitcode) | достаточно документировано; `metal-cpp` |
| AMD | HSACO/LLVM AMDGPU backend | open-source драйвер (ROCm) |

Итак, новый язык = **frontend (парсит твой синтаксис) → IR → LLVM → emit PTX/SPIR-V/MSL → отдать vendor driver**. Драйвер остаётся закрытым и нетронутым.

**Прецеденты — изучай их, они твои настоящие учителя:**

- **CUDA itself** — диалект C++, компилируемый через LLVM (frontend NVCC — это clang).
- **Triton** (OpenAI) — Python-embedded DSL; ты пишешь tile-based kernels, его компилятор сам делает blocking/vectorization. Доказательство, что маленький язык + умный компилятор обгоняет raw CUDA для большинства ML kernels. ([Triton vs CUDA](https://www.technolynx.com/post/triton-vs-cuda/))
- **Mojo** (Modular) — systems language, надмножество Python, нацеленное на CPUs и GPUs через MLIR; самая амбициозная «post-CUDA» попытка. ([обзор](https://www.gankinterview.cn/en/blog/post-cuda-era-under-nvidias-dominance-do-the-mojo-language-and-triton-compiler-s))
- **Halide** — *идея*, которая важнее всего для тебя: отделить **algorithm** (что вычислять) от **schedule** (как раскладывать: tiling, vectorization, parallelization). Компилятор ищет schedules. Это действительно лучшая идея, чем модель OpenCL.
- **SYCL / oneAPI** — single-source C++, где kernels — это lambdas в обычном C++.
- **WGSL** (shading language WebGPU) — modern GPU language design с нуля; читай его spec как документ «как проектировать GPU language в 2020s».
- **F*** / Futhark / Dex** — research languages, доказывающие, что high-level functional code можно компилировать в быстрые GPU kernels.

**В чём твой язык должен обойти OpenCL** (design brief):

1. Single-source (host + kernel в одном файле) — разделение на два языка было UX-killer-ом OpenCL.
2. Safe memory model по умолчанию (bounds, lifetimes) — OpenCL это raw C.
3. Слой scheduling/tiling, который оптимизирует компилятор, в духе Halide/Triton.
4. Эмитить SPIR-V + MSL + PTX с первого дня (LLVM даёт все три почти бесплатно).
5. Zero-cost interop с C++ (вызывать существующий BLAS/ML код).

**Реалистичный путь для тебя:**

1. Закончи Главы 1–2 (особенно: templates, move semantics, threads, Metal, основы LLVM).
2. Изучи **compiler construction**: книга ["Crafting Interpreters"](https://craftinginterpreters.com/) (сначала напиши маленький язык — CPU-шный), затем [Kaleidoscope tutorial](https://llvm.org/docs/tutorial/) от LLVM (JIT compiler на C++, ~2k строк).
3. Напиши крошечный DSL, который компилируется в Metal compute kernels на твоём Mac — например, язык, где `c = a .* b` над массивами автоматически становится Metal kernel. Это реальный, достижимый проект и прямой предок того, что ты хочешь.
4. Затем масштабируй амбиции: LLVM IR → несколько backends, scheduling, type system.

Опыт `ocean` переносится напрямую: ты уже доказал, что можешь держать в голове архитектуру в форме компилятора. Не хватает чисто implementation knowledge — parsing, IRs, LLVM — всё это изучаемо.

---

## Предлагаемый таймлайн (part-time, self-paced)

| Фаза | Фокус | Результат |
|---|---|---|
| 1–2 месяца | Гл.1 §§1–2: синтаксис, pointers, containers (metanit гл. 2–5, 9–10) | упражнения в `basic_syntax/`, выросшие в небольшие программы |
| 2–3 месяца | Гл.1 §§3–4: OOP, templates, move semantics (metanit гл. 6, 8, 11) | класс `Tensor<T>` с matmul |
| 1 месяц | Гл.1 §5 + algorithms + exceptions + RAII idioms | Tensor + тесты + CLI на `std::format` |
| 2–3 месяца | Гл.2: эксперименты с cache, `-O3 -march=native`, SIMD, threads, thread pool | отбенчмарканный параллельный matmul; скелет HTTP-сервера на thread pool |
| 2–3 месяца | Гл.2 §2: Metal compute на твоём Mac, затем концепции CUDA | element-wise ops + matmul, работающие на твоём GPU |
| постоянно | Гл.3: Crafting Interpreters → Kaleidoscope → toy kernel DSL → metal | язык, который компилируется в Metal |

Источники: [metanit C++ tutorial](https://metanit.com/cpp/tutorial/) ·
[en.cppreference.com](https://en.cppreference.com) ·
[Tillcode GPU API comparison](https://tillcode.com/sycl-vs-opencl-vs-vulkan-compute-cross-platform-gpu-api/) ·
[CUDA vs OpenCL 2026](https://www.aestechno.com/en/cuda-vs-opencl-embedded-project-2026/) ·
[OpenCL vs CUDA](https://www.thundercompute.com/blog/opencl-vs-cuda) ·
[C++20 coroutines vs fibers](https://stackoverflow.com/questions/78096398/) ·
[C++20 coroutines explained](https://cppatlas.com/topics/coroutines) ·
[Triton vs CUDA](https://www.technolynx.com/post/triton-vs-cuda/) ·
[Post-CUDA era: Mojo & Triton](https://www.gankinterview.cn/en/blog/post-cuda-era-under-nvidias-dominance-do-the-mojo-language-and-triton-compiler-s)