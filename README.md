# Runner-VC

Cross-platform C++ runtime (`VC_Runner`) for GameMaker: Studio 1.4.9999 (`data.win` / `game.ios` / bytecode v16) games, targeting **Windows (x86 / x64)**, **Linux (i386 / x86_64)**, and **macOS (x86_64 / arm64)**.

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

### Windows (x86 / x64, MSVC + DirectX SDK June 2010)

```bat
:: Use vcvars32.bat for x86, or vcvars64.bat for x64
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
cmake -B build-win64 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-win64
build-win64\Runner.exe -game path\to\data.win
```

### Linux (i386 / x86_64, GCC/Clang)

```bash
# Use -DYOYO_FORCE_M32=ON for i386, or OFF for x86_64
cmake -B build-linux -G Ninja -DYOYO_FORCE_M32=OFF
cmake --build build-linux
./build-linux/runner -game /path/to/data.win
```

### macOS (x86_64 / arm64, Xcode Command Line Tools)

```bash
cmake -B build-macos -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build-macos
./build-macos/Runner.app/Contents/MacOS/Runner -game /path/to/game.ios
```
