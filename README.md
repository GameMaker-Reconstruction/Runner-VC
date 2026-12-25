# GameMaker Studio 1.4.9999 Runner — Source Reconstruction

Faithful C++ source code reconstruction of the YoYo Games GameMaker: Studio (`1.4.9999`, build `2018-10-04`) Runner runtime (`VC_Runner`), preserving the original directory layout, file structure, class/struct binary layouts, and naming conventions — **built, linked, and verified end-to-end on real GameMaker 1.4 games**.

## Reconstruction & Verification Status

- **Complete Runner Own Code**: All **251 Runner translation units** (+ **21 `#include`-d subfiles** and **190 headers** = **462 C/C++ files / 260,299 LOC**) across Layers `L0`–`L6C`, using direct internal `#include`s and upstream `third_party/` headers (no development-phase fallback scaffolding).
- **Standalone Executable (`build-linux32/runner`)**: 32-bit `i386` Linux ELF executable (`6.5 MB`), linking all 8 Runner static layers + 9 vendored upstream `third_party/` static libraries + 32-bit Linux OS libraries with **0 errors and 0 warnings**.
- **Whole-Runner Symbol Parity (`re/audit_whole_runner.py`)**:
  - Whole-archive partial link (`ld -m elf_i386 -r --whole-archive`): **0 duplicate symbols**, **0 undefined Runner symbols**.
  - Global Runner Function Coverage: **7,149 / 7,149 (100.00%)** against `re/linux_runner_dwarf.elf`.
- **Live End-to-End Game Verification (`re/run_e2e_tests.py`)**: **5 / 5** real GameMaker Studio 1.4 (`bc=16`) `data.win` bundles boot, initialize OpenGL 4.5 + YYOpenAL/OpenAL audio, execute GML bytecode, decode PNG textures, and render pixel-perfect frames (`runtime_fixture`, `nsfs`, `YoYoYo_Engine`, `data_with_shader`, `Celeste`).

## Baseline & Ground Truth

- **Primary Binary Target**: Linux `i386` (`analysis/YYC/Linux/libyoyo_yyc-i386.a`), synthesized into a single full-DWARF ELF (`re/linux_runner_dwarf.elf`) with 14,920 symbols, 5.05 MB `.debug_info`, 755 KB `.debug_line`, and 380 named PLT external imports.
- **Supplementary Type Baseline**: macOS `i386` Apple Clang 9.0 DWARF (`analysis/Interpreted/Mac/.../libyoyo_interpreted.a`) used to verify 32-bit binary layout parity and supplement Clang 3.4 type omissions.
- **Official Verbatim Headers**: `src/Files/LLVM/{YYStd.h,YYSlot.h,Ref.h,YYGML.h}` copied directly from `analysis/YYC/include/`.

## Repository Layout

- `src/` — Complete reconstructed Runner C++ source tree mirroring original `VC_Runner/` paths (`Platform/`, `Linux/`, `Files/...`) plus modular `src/cmake/layer*_sources.cmake` manifests.
- `third_party/` — 9 exact-ABI upstream C/C++ libraries built statically (`LiquidFun 0.9.0`, `Spine-C 3.4.02`, `Tremor`, `libogg 1.3.5`, `json-c 0.9`, `giflib 5.0.5`, `PCRE 8.45`, `freealut 1.1.0`, `libzip 0.9.3`), reproducible via `re/fetch_third_party.py`.
- `docs/` — Architecture specification, layered module inventory, and verification notes ([docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)).
- `re/` — Reverse-engineering toolchain, DWARF manifests, extracted C++ type headers, whole-Runner link audit (`re/audit_whole_runner.py`), E2E runner harness (`re/run_e2e_tests.py`), and exported Hex-Rays pseudocode.
- `analysis/` — Original distribution assets (read-only).

## Building & Running (Linux / WSL2 Ubuntu 24.04 i386)

### 1. Install 32-bit OS & Stable Dev Packages

```bash
sudo dpkg --add-architecture i386 && sudo apt update && sudo apt install -y \
  g++-multilib libc6-dev-i386 cmake ninja-build \
  libx11-dev:i386 libxrandr-dev:i386 libxxf86vm-dev:i386 \
  libgl-dev:i386 libgl1-mesa-dri:i386 \
  libcurl4-openssl-dev:i386 zlib1g-dev:i386 \
  libpng-dev:i386 libjpeg-dev:i386 libfreetype-dev:i386 \
  libopenal1:i386
```

### 2. Fetch Upstream `third_party/` (if not already present) & Build

```bash
python3 re/fetch_third_party.py
cmake -B build-linux32 -G Ninja -DYOYO_FORCE_M32=ON
cmake --build build-linux32
```

### 3. Run a GameMaker 1.4 Game & Audit

```bash
./build-linux32/runner -game /path/to/data.win
python3 re/audit_whole_runner.py
```

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the full layer breakdown, coding standards, third-party integration details, and multi-platform expansion path (Win32 / macOS).
