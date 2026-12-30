# Runner-VC

Cross-platform C++ runtime (`VC_Runner`) for GameMaker: Studio 1.4.9999 (`data.win` / `game.ios` / bytecode v16) games, targeting **Win32 (x86)**, **Linux (i386)**, and **macOS (x86_64)**.

## Tech Stack

- **Language & Build**: C++11 / C / Objective-C / Objective-C++ (MRC), CMake, Ninja
- **Graphics & Windowing**:
  - **Win32**: Direct3D 9 / D3DX9 (HLSL), Win32 API, GDI+
  - **Linux**: OpenGL / GLX (GLSL), X11 (`Xrandr`, `Xxf86vm`)
  - **macOS**: OpenGL / `NSOpenGLContext` (GLSL, PVRTC software decode), Cocoa / AppKit, `CoreVideo` (`CVDisplayLink`)
- **Audio**: YYOpenAL / OpenAL (`DirectSound` on Win32, `libopenal` on Linux, `CoreAudio` / `AudioUnit` + `NSSound` on macOS), `freealut 1.1.0`, `Tremor` + `libogg 1.3.5`
- **Input**: DirectInput 8 & XInput (Win32), X11 / Linux joystick API (Linux), Cocoa NSEvent / `GameController.framework` & `libYoYoGamepad.dylib` (macOS)
- **Networking & HTTP**: WinSock2 & WinINet (Win32), POSIX sockets & `libcurl` (Linux), POSIX sockets, `NSURLSession` (`ASIHTTPRequest`), `SystemConfiguration` (`Reachability`) (macOS)
- **Scripting & VM**: GML bytecode virtual machine (`bc=16`), built-in GML runtime library, embedded ECMAScript engine (`PCRE 8.45`, `json-c 0.9`)
- **Physics & Animation**: `LiquidFun 0.9.0` (Box2D), `Spine-C 3.4.02`
- **Assets & Codecs**: `FreeType 2.8`, `libpng 1.6.43`, `libjpeg 9e`, `giflib 5.0.5`, `zlib 1.3.1`, `libzip 0.9.3`

## Directory Structure

- `src/` — Engine core, GML VM, graphics/audio/input/networking subsystems, and `Win32/`, `Linux/`, & `Mac/` / `Mac_Runner/` platform layers
- `third_party/` — Vendored static C/C++ dependencies

## Building & Running

### Windows (x86, MSVC + DirectX SDK June 2010)

```bat
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
cmake -B build-win32 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-win32
build-win32\Runner.exe -game path\to\data.win
```

### Linux (i386, GCC/Clang)

```bash
cmake -B build-linux32 -G Ninja -DYOYO_FORCE_M32=ON
cmake --build build-linux32
./build-linux32/runner -game /path/to/data.win
```

### macOS (x86_64, Xcode Command Line Tools)

```bash
cmake -B build-macos -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=x86_64
cmake --build build-macos
./build-macos/Runner.app/Contents/MacOS/Runner -game /path/to/game.ios
```
