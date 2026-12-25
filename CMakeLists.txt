cmake_minimum_required(VERSION 3.16)
project(GMSRunner LANGUAGES C CXX)

# ============================================================================
# GameMaker Studio 1.4.9999 Runner - Faithful Source Reconstruction
# Primary target: Linux i386 (matching libyoyo_yyc-i386.a DWARF baseline)
# ============================================================================

option(YOYO_FORCE_M32 "Compile as 32-bit i386 to match original Linux Runner ABI" ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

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

# Include root mirrors the original VC_Runner directory layout
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)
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
endif()
if(EXISTS "/usr/include/freetype2")
    include_directories("/usr/include/freetype2")
endif()
add_compile_definitions(__LINUX__ __YYLINUX__)

# ----------------------------------------------------------------------------
# Layer 1: Foundation (Platform, Files/Base, Linux, Files/LLVM, Files/Platform)
# Populated incrementally as modules are reconstructed and verified.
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
# Layer 4: GML Bytecode VM, Main Loop & Entry Points (Milestone M1)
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
# Layer 5: Graphics, OpenGL Backend, Shaders, Vertex, Particles & Animation (M2)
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
# Upstream Third-Party Libraries (LiquidFun 0.9.0, Spine-C 3.4.02, Tremor,
# libogg, json-c 0.9, giflib 5.0.5, PCRE 8.45, freealut 1.1.0)
# ----------------------------------------------------------------------------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/CMakeLists.txt")
    add_subdirectory(third_party)
endif()

# ----------------------------------------------------------------------------
# Aggregate Runner Library Target (all 8 layers / 251 translation units)
# Downstream executable targets can link `yoyo_runner_libs` alongside upstream
# third-party libraries (FreeType, LiquidFun/Box2D, Spine-C, Tremor/libogg,
# libzip, libpng, libjpeg, giflib, json-c, PCRE, freealut) and Linux OS libs.
# ----------------------------------------------------------------------------
add_library(yoyo_runner_libs INTERFACE)
target_include_directories(yoyo_runner_libs INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.24)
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
# Standalone Linux i386 Runner Executable
# Automatically enabled when 32-bit OS/dev libraries are installed under
# /usr/lib/i386-linux-gnu (or forced via -DYOYO_BUILD_RUNNER_EXE=ON).
# ----------------------------------------------------------------------------
option(YOYO_BUILD_RUNNER_EXE "Build standalone Linux i386 Runner executable when i386 system libs are present" ON)

if(YOYO_BUILD_RUNNER_EXE AND TARGET yoyo_third_party_libs)
    set(YOYO_I386_LIBDIR "/usr/lib/i386-linux-gnu")
    if(EXISTS "${YOYO_I386_LIBDIR}/libX11.so" AND EXISTS "${YOYO_I386_LIBDIR}/libGL.so")
        # Dummy C++ entry translation unit; real main() lives in yoyo_layer4 (Linux/GameMakerM.cpp)
        file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/runner_entry_stub.cpp"
            "// Links standalone Linux i386 Runner executable (main() in src/Linux/GameMakerM.cpp)\n"
        )
        add_executable(runner "${CMAKE_CURRENT_BINARY_DIR}/runner_entry_stub.cpp")
        target_link_directories(runner PRIVATE "${YOYO_I386_LIBDIR}")
        # Link all 8 Runner layers + 8 upstream static libs inside a rescan group
        # so cross-layer and YYOpenAL <-> freealut references resolve cleanly.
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
        # Export Runner symbols for external GML extensions (dlopen) and stack traces
        target_link_options(runner PRIVATE -rdynamic)
    else()
        message(STATUS "Skipping standalone 'runner' executable: 32-bit X11/GL libraries not found in ${YOYO_I386_LIBDIR}")
    endif()
endif()
