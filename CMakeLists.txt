cmake_minimum_required(VERSION 3.16)
project(GMSRunner LANGUAGES C CXX)

# ============================================================================
# GameMaker Studio 1.4.9999 Runner - Faithful Source Reconstruction
# Supported targets:
#   - Linux i386 (32-bit OpenGL / X11 / YYOpenAL)
#   - Win32 x86  (32-bit Direct3D 9 / DirectInput / DirectSound / WinSock2)
# ============================================================================

option(YOYO_FORCE_M32 "Compile as 32-bit i386 to match original Runner ABI" ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

if(WIN32)
    # Locate DirectX SDK (June 2010) for d3d9/d3dx9/dinput8/dsound headers and x86 libs
    if(DEFINED ENV{DXSDK_DIR} AND EXISTS "$ENV{DXSDK_DIR}/Include/d3d9.h")
        set(YOYO_DXSDK_DIR "$ENV{DXSDK_DIR}")
    elseif(EXISTS "C:/Program Files (x86)/Microsoft DirectX SDK (June 2010)/Include/d3d9.h")
        set(YOYO_DXSDK_DIR "C:/Program Files (x86)/Microsoft DirectX SDK (June 2010)")
    endif()

    if(MSVC)
        add_compile_options(
            /W1
            /EHsc
            /MP
            /wd4005 /wd4018 /wd4068 /wd4101 /wd4244 /wd4267 /wd4305 /wd4309 /wd4311 /wd4312 /wd4477 /wd4800 /wd4838 /wd4996
        )
    endif()

    add_compile_definitions(
        WIN32
        _WINDOWS
        WIN_CLASSIC
        USE_YYOPENAL
        USE_FREETYPE
        _UNICODE
        UNICODE
        _CRT_SECURE_NO_WARNINGS
        _CRT_NONSTDC_NO_DEPRECATE
        NOMINMAX
        ZIP_STATIC
        PCRE_STATIC
    )
else()
    if(YOYO_FORCE_M32 AND (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang"))
        add_compile_options(-m32)
        add_link_options(-m32)
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(
            -Wno-write-strings
            -Wno-deprecated-declarations
            -Wno-unused-parameter
            $<$<COMPILE_LANGUAGE:CXX>:-Wno-invalid-offsetof>
        )
    endif()

    add_compile_definitions(__LINUX__ __YYLINUX__)
endif()

# Include root mirrors the original VC_Runner directory layout
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)
if(WIN32)
    include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/Win32)
    if(YOYO_DXSDK_DIR)
        include_directories("${YOYO_DXSDK_DIR}/Include")
    endif()
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party")
    include_directories(
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/giflib-5.0.5/lib"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libzip-0.9.3/lib"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/tremor"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libogg/include"
        "${CMAKE_CURRENT_BINARY_DIR}/third_party/ogg_gen"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/spine-c/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/liquidfun"
        "${CMAKE_CURRENT_BINARY_DIR}/third_party/pcre-8.45"
    )
    if(WIN32)
        include_directories(
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/zlib-1.3.1"
            "${CMAKE_CURRENT_BINARY_DIR}/third_party/png_gen"
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libpng-1.6.43"
            "${CMAKE_CURRENT_BINARY_DIR}/third_party/jpeg_gen"
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libjpeg-9e"
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/freetype-2.8/include"
        )
    endif()
endif()
if(NOT WIN32 AND EXISTS "/usr/include/freetype2")
    include_directories("/usr/include/freetype2")
endif()

# ----------------------------------------------------------------------------
# Layer 1: Foundation (Platform, OS primitives, Files/Base, Files/LLVM, Files/Platform)
# ----------------------------------------------------------------------------
set(YOYO_LAYER1_SOURCES)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer1_sources.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer1_sources.cmake")
endif()

if(YOYO_LAYER1_SOURCES)
    add_library(yoyo_layer1 STATIC ${YOYO_LAYER1_SOURCES})
    target_include_directories(yoyo_layer1 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
endif()

# ----------------------------------------------------------------------------
# Layer 2: Core Object Model & Variable System (Event, Object, Variable, Instance)
# ----------------------------------------------------------------------------
set(YOYO_LAYER2_SOURCES)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer2_sources.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer2_sources.cmake")
endif()

if(YOYO_LAYER2_SOURCES)
    add_library(yoyo_layer2 STATIC ${YOYO_LAYER2_SOURCES})
    target_include_directories(yoyo_layer2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(yoyo_layer2 PUBLIC yoyo_layer1)
endif()

# ----------------------------------------------------------------------------
# Layer 3: WAD/IFF Loading, I/O, Buffers & Core Asset Classes
# ----------------------------------------------------------------------------
set(YOYO_LAYER3_SOURCES)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer3_sources.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer3_sources.cmake")
endif()

if(YOYO_LAYER3_SOURCES)
    add_library(yoyo_layer3 STATIC ${YOYO_LAYER3_SOURCES})
    target_include_directories(yoyo_layer3 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(yoyo_layer3 PUBLIC yoyo_layer2)
endif()

# ----------------------------------------------------------------------------
# Layer 4: GML Bytecode VM, Main Loop & Entry Points
# ----------------------------------------------------------------------------
set(YOYO_LAYER4_SOURCES)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer4_sources.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer4_sources.cmake")
endif()

if(YOYO_LAYER4_SOURCES)
    add_library(yoyo_layer4 STATIC ${YOYO_LAYER4_SOURCES})
    target_include_directories(yoyo_layer4 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(yoyo_layer4 PUBLIC yoyo_layer3)
endif()

# ----------------------------------------------------------------------------
# Layer 5: Graphics, D3D9/OpenGL Backend, Shaders, Vertex, Particles & Animation
# ----------------------------------------------------------------------------
set(YOYO_LAYER5_SOURCES)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer5_sources.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer5_sources.cmake")
endif()

if(YOYO_LAYER5_SOURCES)
    add_library(yoyo_layer5 STATIC ${YOYO_LAYER5_SOURCES})
    target_include_directories(yoyo_layer5 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(yoyo_layer5 PUBLIC yoyo_layer4)
endif()

# ----------------------------------------------------------------------------
# Layer 6: Engine Subsystems (Support, Sound, Physics, Networking, Debug,
#          Steam, IAP, Motion, Extension, Function, Javascript)
# ----------------------------------------------------------------------------
set(YOYO_LAYER6A_SOURCES)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer6a_sources.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer6a_sources.cmake")
endif()

if(YOYO_LAYER6A_SOURCES)
    add_library(yoyo_layer6a STATIC ${YOYO_LAYER6A_SOURCES})
    target_include_directories(yoyo_layer6a PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(yoyo_layer6a PUBLIC yoyo_layer5)
endif()

set(YOYO_LAYER6B_SOURCES)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer6b_sources.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer6b_sources.cmake")
endif()

if(YOYO_LAYER6B_SOURCES)
    add_library(yoyo_layer6b STATIC ${YOYO_LAYER6B_SOURCES})
    target_include_directories(yoyo_layer6b PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(yoyo_layer6b PUBLIC yoyo_layer6a)
endif()

set(YOYO_LAYER6C_SOURCES)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer6c_sources.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/src/cmake/layer6c_sources.cmake")
endif()

if(YOYO_LAYER6C_SOURCES)
    add_library(yoyo_layer6c STATIC ${YOYO_LAYER6C_SOURCES})
    target_include_directories(yoyo_layer6c PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(yoyo_layer6c PUBLIC yoyo_layer6b)
endif()

# ----------------------------------------------------------------------------
# Upstream Third-Party Libraries
# ----------------------------------------------------------------------------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/CMakeLists.txt")
    add_subdirectory(third_party)
endif()

# ----------------------------------------------------------------------------
# Aggregate Runner Library Target (all 8 layers)
# ----------------------------------------------------------------------------
add_library(yoyo_runner_libs INTERFACE)
target_include_directories(yoyo_runner_libs INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(NOT MSVC AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.24)
    target_link_libraries(yoyo_runner_libs INTERFACE
        "$<LINK_GROUP:RESCAN,yoyo_layer1,yoyo_layer2,yoyo_layer3,yoyo_layer4,yoyo_layer5,yoyo_layer6a,yoyo_layer6b,yoyo_layer6c>"
    )
else()
    target_link_libraries(yoyo_runner_libs INTERFACE
        yoyo_layer6c yoyo_layer6b yoyo_layer6a yoyo_layer5
        yoyo_layer4 yoyo_layer3 yoyo_layer2 yoyo_layer1
    )
endif()

# ----------------------------------------------------------------------------
# Standalone Runner Executable (Win32 x86 or Linux i386)
# ----------------------------------------------------------------------------
option(YOYO_BUILD_RUNNER_EXE "Build standalone Runner executable" ON)

if(YOYO_BUILD_RUNNER_EXE AND TARGET yoyo_third_party_libs)
    if(WIN32)
        file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/runner_entry_stub.cpp"
            "// Links standalone Win32 x86 Runner executable (WinMain in src/Win32/GameMakerM.cpp)\n"
        )
        add_executable(Runner WIN32
            "${CMAKE_CURRENT_BINARY_DIR}/runner_entry_stub.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Win32/Runner.rc"
        )
        target_include_directories(Runner PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/Win32")
        if(YOYO_DXSDK_DIR)
            target_link_directories(Runner PRIVATE "${YOYO_DXSDK_DIR}/Lib/x86")
        endif()
        target_link_libraries(Runner PRIVATE
            yoyo_layer1
            yoyo_layer2
            yoyo_layer3
            yoyo_layer4
            yoyo_layer5
            yoyo_layer6a
            yoyo_layer6b
            yoyo_layer6c
            yoyo_third_party_libs
            d3d9
            d3dx9
            dinput8
            dxguid
            dsound
            xinput
            ws2_32
            wininet
            winmm
            gdiplus
            comctl32
            comdlg32
            version
            dbghelp
            wbemuuid
            ole32
            oleaut32
            uuid
            shlwapi
            iphlpapi
            shell32
            advapi32
            gdi32
            user32
            kernel32
        )
        if(MSVC)
            # Ensure WinMain from yoyo_layer4 is always pulled in by the linker
            target_link_options(Runner PRIVATE
                "/INCLUDE:_WinMain@16"
                "/SAFESEH:NO"
            )
        endif()
    else()
        set(YOYO_I386_LIBDIR "/usr/lib/i386-linux-gnu")
        if(EXISTS "${YOYO_I386_LIBDIR}/libX11.so" AND EXISTS "${YOYO_I386_LIBDIR}/libGL.so")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/runner_entry_stub.cpp"
                "// Links standalone Linux i386 Runner executable (main() in src/Linux/GameMakerM.cpp)\n"
            )
            add_executable(runner "${CMAKE_CURRENT_BINARY_DIR}/runner_entry_stub.cpp")
            target_link_directories(runner PRIVATE "${YOYO_I386_LIBDIR}")
            target_link_libraries(runner PRIVATE
                -Wl,--start-group
                -Wl,--whole-archive
                yoyo_layer1
                yoyo_layer2
                yoyo_layer3
                yoyo_layer4
                yoyo_layer5
                yoyo_layer6a
                yoyo_layer6b
                yoyo_layer6c
                -Wl,--no-whole-archive
                yoyo_third_party_libs
                -Wl,--end-group
                X11
                Xrandr
                Xxf86vm
                GL
                curl
                z
                png
                jpeg
                freetype
                pthread
                dl
                rt
                m
            )
            target_link_options(runner PRIVATE -rdynamic)
        else()
            message(STATUS "Skipping standalone 'runner' executable: 32-bit X11/GL libraries not found in ${YOYO_I386_LIBDIR}")
        endif()
    endif()
endif()
