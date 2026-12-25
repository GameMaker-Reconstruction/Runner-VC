# GameMaker Studio 1.4.9999 Runner — Architecture & Reconstruction Reference

## 1. Codebase Scope

Full DWARF analysis of `libyoyo_yyc-i386.a` (**527 compilation units**, **10,567 functions**) partitions cleanly into Runner own code versus upstream open-source third-party libraries:

- **Reconstructed Runner Own Code**: **251 compiled translation units** (+ **21 `#include`-d subfiles** and **190 headers** = **462 C/C++ files**, **260,299 LOC**):
  - **218 core engine CUs** (all original `VC_Runner` modules across `Platform/`, `Linux/`, and `Files/`, excluding `Files/Javascript/Javascript_pcre.c` which is verbatim upstream PCRE 8.x).
  - **33 custom audio mixer CUs**: YoYo Games' `Files/Sound/OpenAL/SoundHardware.cpp` facade and custom `Files/Sound/YYOpenAL/` software mixer (including YoYo-specific OpenAL extensions `alBufferDebugName`, `alBufferMarkNeedsFreed`, `alcSetListenerMask`, `alSourceSetListenerMask`, `YYAudioDrawDebug`).
  - **20 unity-included JavaScript runtime subfiles** (`Files/Javascript/Javascript_*.cpp`, David Gay `gdtoa`/`dtoa`, and `utf8proc.cpp` with verbatim Unicode tables) plus `Platform/Thread_pthread.cpp`.
- **Upstream Third-Party Libraries** (**276 CUs** in `libyoyo_yyc-i386.a`, linked directly against upstream open-source releases in `third_party/` and 32-bit OS libraries rather than reconstructed):
  - `freetype-2.8` (33 files)
  - `liquidfun` / Box2D (50 files)
  - `spine-c` (31 files)
  - `tremor` + `libogg` (15 files)
  - `libzip` (54 files)
  - `libpng` (15 files)
  - `libjpeg` (47 files)
  - `giflib` (7 files)
  - `json-c-0.9` (8 files)
  - `pcre` 8.x (`Files/Javascript/Javascript_pcre.c`, 1 file)
  - `freealut` (15 files)

## 2. Original Coding & Naming Conventions

To maintain strict faithfulness to the original `VC_Runner` codebase:

- **Directory & File Layout**:
  - `src/yoyo_types.h`, `src/GameMaker.h`, `src/GameMaker.cpp`, `src/iPad_RomFileData.cpp`
  - `src/Platform/` — Cross-platform primitives, memory manager, math, generic containers (`LinkedList.h`, `SLinkedList.h`, `OLinkedList.h`, `List.h`, `Hash.h`, `RingBuffer.h`, `SMemoryArray.h`, `YYStrBuilder.h`, `MemoryManager.h`, `Matrix.h`, `Vector3.h`, `CRC.h`, `mutex.h`, `Thread.h`).
  - `src/Linux/` — Linux platform entry & OS primitives (`GameMakerM.cpp`, `mutexM.cpp`, `ThreadM.cpp`, `ProfileM.cpp`, `MemoryManagerInitM.cpp`).
  - `src/Files/<Subsystem>/` — Core engine modules. Platform-specific implementation files use the `M` suffix (e.g., `ConsoleM.cpp`, `UtilsM.cpp`, `Graphics_WindowM.cpp`, `Runner_FormM.cpp`, `yySocketM.cpp`) under a platform subdirectory (e.g., `Files/Base/Linux/ConsoleM.cpp`).
- **Naming Style**:
  - Member fields: `m_name` (or legacy `i_*`, `f_*`, `p*` where present in DWARF).
  - Function parameters: `_pName`, `_size`, `_index`, etc.
  - Globals: `g_*` (or module-prefixed such as `Run_Room`, `Run_Running`, `dbg_csol`, `g_RomDisk`).
  - GML built-in functions: `F_<Name>(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)`.
  - Built-in variable accessors: `GV_<Name>` / `SV_<Name>`.
- **Binary Layout Fidelity**:
  - Reconstructed structs and classes with known 32-bit DWARF layouts enforce `YY_LAYOUT_ASSERT(sizeof(T) == N, ...)` and key `offsetof` assertions under `i386` (e.g., `CInstance` = 432 B, `YYObjectBase` = 100 B, `CGCGeneration` = 80 B, `RValue` = 16 B).
- **Language**: All source code comments, header banners, and architecture documentation are written in English.

## 3. Completed Layered Reconstruction Summary

All layers compile cleanly into modular static libraries (`libyoyo_layer1.a` .. `libyoyo_layer6c.a`) aggregated under the CMake `yoyo_runner_libs` INTERFACE target:

| Layer | CMake Target | Modules | Compiled TUs | Included `.cpp` | Source LOC | Archive Size | Status |
| :--- | :--- | :--- | ---: | ---: | ---: | ---: | :--- |
| **L0** | — | Project scaffolding, `yoyo_types.h`, `Platform/common.h`, verbatim `Files/LLVM/{YYStd,YYSlot,Ref,YYGML}.h` | — | — | — | — | **Done** |
| **L1** | `yoyo_layer1` | `Platform/`, `Files/Base/`, `Linux/` (OS primitives), `Files/LLVM/` (`Ref.cpp`, `LLVM.cpp`), `Files/Platform/` (`cARRAY_*`, `RomDisk`, `TBitmap`, `TFont`, `TFormM`) | 24 | 1 | 3,949 | 197 KB | **Done** |
| **L2** | `yoyo_layer2` | `Files/Event/`, `Files/Object/`, `Files/Variable/` (206 built-in variables), `Files/Instance/` (`CInstance`, `YYObjectBase`, GC generations) | 11 | 0 | 11,726 | 514 KB | **Done** |
| **L3** | `yoyo_layer3` | `Files/Runner/` (`YYFile.h` 70 IFF structs), `Files/Option/`, `Files/Language/`, `Files/IO/`, `Files/Buffer/`, `Files/Script/`, `Files/TimeLine/`, `Files/Path/`, `Files/Background/`, `Files/Font/`, `Files/Sprite/` (SWF + Spine + collision), `Files/Room/` (153 layer funcs) | 36 | 0 | 35,649 | 1.1 MB | **Done** |
| **L4** | `yoyo_layer4` | `Files/Code/` (GML bytecode VM, disassembler, GC, 515 constants), `Files/Run/` (`RTree`, main loop, collision, input, score, save/load), `GameMaker.cpp`, `Linux/GameMakerM.cpp` (`main`), `iPad_RomFileData.cpp` (532,992 B `g_RomDisk`) | 22 | 0 | 56,687 | 1.5 MB | **Done** |
| **L5** | `yoyo_layer5` | `Files/Graphics_API/` (`CommonOpenGL/*M.cpp`, 14 verbatim GLSL shaders), `Files/Graphics/` (`CCamera`, `PrimBuilder`, `Graphics_*`, X11/GLX window), `Files/Shader/`, `Files/Vertex/`, `Files/Particle/`, `Files/Animation/` (Spine skeleton animation) | 39 | 0 | 26,853 | 748 KB | **Done** |
| **L6A** | `yoyo_layer6a` | `Files/Support/` (`CDS_*`, `CStream`, DLL, MD5, SHA1), `Files/Motion/`, `Files/Extension/`, `Files/DPlay/`, `Files/Trigger/`, `Files/Action/`, `Files/Sound/` (13 core audio CUs), `Files/Physics/` (7 Box2D/LiquidFun CUs), `Files/Networking/` (4 socket/HTTP CUs), `Files/Debug/`, `Files/Steam/` (9 CUs), `Files/IAP/` | 61 | 0 | 30,356 | 1.4 MB | **Done** |
| **L6B** | `yoyo_layer6b` | `Files/Function/` — Complete GML standard library (all 24 files: Graphics, 3D, Data Structures, YoYo, Resource, Math, Game, Action, Physics, Misc, File, Sound, Steam, Interaction, IAP, Gamepad incl. 38,495 B `pGameControllDB`, Particles, Metro, Push + 5 `Linux/*M.cpp`) | 24 | 0 | 43,332 | 1.5 MB | **Done** |
| **L6C** | `yoyo_layer6c` | `Files/Javascript/Javascript.cpp` (unity-building 20 subfiles: ES core/builtins, RegExp, David Gay `dtoa`/`gdtoa`, `utf8proc`) + `Files/Sound/OpenAL/SoundHardware.cpp` + 32 `Files/Sound/YYOpenAL/` custom OpenAL software mixer CUs | 34 | 20 | 28,336 | 954 KB | **Done** |
| **Total** | **`yoyo_runner_libs`** | **All Runner Own Code** (+ **190 `.h`/`.hpp` headers**, 32,074 lines) | **251** | **21** | **228,225** (+32,074 `.h` = **260,299**) | **7.9 MB** | **100% Complete** |

## 4. Verification, Standalone Executable & End-to-End Runtime Testing

1. **DWARF & Decompilation Ground Truth**:
   - Original header layouts extracted via `re/extract_dwarf.py`, `re/extract_headers_map.py`, and `re/dump_header_spec.py`.
   - Hex-Rays pseudocode exported for all 252 Runner + `SoundHardware`/`YYOpenAL` translation units into `re/decompiled/`.
2. **32-Bit Clean Compilation & Executable Linking (`build-linux32/runner`)**:
   - Compiled with WSL2 Ubuntu `g++ 13.3.0 -m32` + CMake + Ninja: **0 errors, 0 warnings**.
   - Standalone `runner` executable (`6.5 MB`, ELF 32-bit `i386`) links `--whole-archive` `yoyo_layer1..6c` + 9 vendored exact-ABI upstream static libraries in `third_party/` (`LiquidFun 0.9.0`, `Spine-C 3.4.02`, `Tremor`, `libogg 1.3.5`, `json-c 0.9`, `giflib 5.0.5`, `PCRE 8.45`, `freealut 1.1.0` bound directly to embedded `YYOpenAL`, and `libzip 0.9.3`) + 32-bit system libraries (`libX11`, `libXrandr`, `libXxf86vm`, `libGL`, `libcurl`, `libz`, `libpng16`, `libjpeg8`, `libfreetype`, `libopenal1` via `dlopen`).
3. **Whole-Runner Link & Symbol Parity Audit (`re/audit_whole_runner.py`)**:
   - Partial link across all 8 Runner static archives (`ld -m elf_i386 -r --whole-archive libyoyo_layer{1..6c}.a`): **SUCCESS** (`6.12 MB`), **0 duplicate symbols (ODR-clean)**.
   - **Global Runner Function Coverage**: **`7,149 / 7,149 (100.00%)`** matched against `re/linux_runner_dwarf.elf`, **`0` missing Runner symbols**.
4. **Live End-to-End Game Verification (`re/run_e2e_tests.py`)**:
   - Verified **5 / 5** real GameMaker Studio 1.4 (`bc=16`) `data.win` game bundles under WSLg (`X11` + Mesa OpenGL 4.5 Direct Rendering + PulseAudio `libopenal.so.1`):
     - `runtime_fixture` (`3.2 KB`), `nsfs` (`12 KB`), `YoYoYo_Engine` (`1.34 MB`), `data_with_shader` (`1.02 MB`), and `Celeste` (`5.01 MB`) — all boot, execute GML VM bytecode, load PNG texture pages, resize windows (`640x360 -> 1440x810`), and render verified live OpenGL frames with zero crashes.
   - Runtime issues uncovered & fixed during live E2E testing:
     - `PNG_Main.cpp`: replaced hardcoded `"1.4.19"` with `PNG_LIBPNG_VER_STRING` for `libpng16` runtime compatibility.
     - `LoadSave.cpp`: switched `LoadSave::_FileExists` to `stat64` to support 64-bit NTFS/9p inodes under WSL2 `/mnt/c`.
     - `Linux/GameMakerM.cpp`: null-terminated `readlink()` in `GetExeName()` and preserved explicit `-game <path>` CLI flags.
     - `Runner_Form.cpp`: auto-detected interpreted VM vs YYC mode (`g_fYYC = (g_pLLVMVars->nYYCode > 0)`) and guarded empty `g_pLLVMVars->ppVars` tables in VM mode.
     - `VM_Exec.cpp`: fixed `extern List<CInstance*>` declarations for `g_InstanceChangeArray` / `g_InstanceActivateDeactive` inside `DoPushEnv` and `AddChangingInstances`/`AddDeactivatingInstances`.
     - `Room_Class.h` / `Room_Class.cpp`: passed `eDelete_none` to `CInstance::ms_ID2Instance.Delete(...)` before `m_Active`/`m_Deactive.Delete(..., eDelete_delete)` to eliminate double-free on instance destruction.

## 5. Multi-Platform Expansion Roadmap

Because platform-specific code is strictly isolated behind the original `VC_Runner` `*M.cpp` boundary (`Linux/`, `Files/*/Linux/*M.cpp`, `Files/Graphics_API/CommonOpenGL/*M.cpp`, `Files/Networking/Sockets/yySocketM.cpp`):

- **Linux Executable Integration**: Build/install 32-bit upstream libraries (the 11 libraries listed in Section 1) and add a `Runner` executable target linking `yoyo_runner_libs` to execute real `.unx` / `.win` GameMaker 1.4 IFF WAD bundles.
- **Win32 Backend**: Add `src/Win32/` and `Files/*/Win32/*M.cpp` (Direct3D 9, DirectInput, WinSock, Win32 windowing) guided by `analysis/YYC/Win32/lib/YoYo.lib` (544 COFF objects with 15.2 MB `.debug$S` source paths, line tables, and symbol names).
- **macOS Backend**: Add `src/Mac/` and `Files/*/Mac/*M.cpp` (Cocoa/Objective-C++ windowing & I/O) guided by `analysis/Interpreted/Mac/.../libyoyo_interpreted.a` (572 Mach-O objects with full Apple Clang 9.0 DWARF) and `analysis/Mac/Mac-YoYoRunner.dmg`.
