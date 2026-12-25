# ============================================================================
# GameMaker Studio 1.4.9999 Runner — Upstream Third-Party Libraries (i386)
# Builds the 8 upstream libraries not shipped with matching ABIs on modern
# Linux distributions as clean static archives:
#   1. LiquidFun 0.9.0   (Box2D + particles)
#   2. Spine-C 3.4.02    (skeletal animation runtime)
#   3. libogg 1.3.5      (Ogg bitstream framing)
#   4. Tremor            (fixed-point Ogg Vorbis decoder, 4-arg ov_read)
#   5. json-c 0.9        (legacy JSON API used by DSMap/JS)
#   6. giflib 5.0.5      (1-arg DGifCloseFile + EGifGCBToExtension)
#   7. PCRE 8.45         (8-bit RegExp engine for Files/Javascript)
#   8. freealut 1.1.0    (compiled directly against embedded YYOpenAL)
# ============================================================================

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-w)
endif()

# ----------------------------------------------------------------------------
# 1. LiquidFun 0.9.0 (Box2D + Particle System)
# ----------------------------------------------------------------------------
file(GLOB_RECURSE YOYO_LIQUIDFUN_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/liquidfun/Box2D/*.cpp"
)
list(APPEND YOYO_LIQUIDFUN_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/liquidfun_yoyo_glue.cpp"
)
add_library(yoyo_liquidfun STATIC ${YOYO_LIQUIDFUN_SOURCES})
target_include_directories(yoyo_liquidfun PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/liquidfun"
)

# ----------------------------------------------------------------------------
# 2. Spine-C 3.4.02
# ----------------------------------------------------------------------------
file(GLOB YOYO_SPINE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/spine-c/src/spine/*.c"
)
add_library(yoyo_spine_c STATIC ${YOYO_SPINE_SOURCES})
target_include_directories(yoyo_spine_c PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/spine-c/include"
)

# ----------------------------------------------------------------------------
# 3. libogg 1.3.5
# ----------------------------------------------------------------------------
set(INCLUDE_INTTYPES_H 1)
set(INCLUDE_STDINT_H 1)
set(INCLUDE_SYS_TYPES_H 1)
set(SIZE16 "int16_t")
set(USIZE16 "uint16_t")
set(SIZE32 "int32_t")
set(USIZE32 "uint32_t")
set(SIZE64 "int64_t")
set(USIZE64 "uint64_t")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/libogg/include/ogg/config_types.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/ogg_gen/ogg/config_types.h"
    @ONLY
)
add_library(yoyo_ogg STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/libogg/src/bitwise.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/libogg/src/framing.c"
)
target_include_directories(yoyo_ogg PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/libogg/include"
    "${CMAKE_CURRENT_BINARY_DIR}/ogg_gen"
)

# ----------------------------------------------------------------------------
# 4. Tremor (Xiph fixed-point Ogg Vorbis)
# ----------------------------------------------------------------------------
add_library(yoyo_tremor STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/block.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/codebook.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/floor0.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/floor1.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/info.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/mapping0.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/mdct.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/registry.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/res012.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/sharedbook.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/synthesis.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/vorbisfile.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor/window.c"
)
target_include_directories(yoyo_tremor PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/tremor"
)
target_compile_definitions(yoyo_tremor PRIVATE HAVE_ALLOCA=1 HAVE_ALLOCA_H=1)
target_link_libraries(yoyo_tremor PUBLIC yoyo_ogg)

# ----------------------------------------------------------------------------
# 5. json-c 0.9
# ----------------------------------------------------------------------------
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/jsonc_gen/config.h" "
#define HAVE_DLFCN_H 1
#define HAVE_FCNTL_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_LIMITS_H 1
#define HAVE_MALLOC 1
#define HAVE_MEMORY_H 1
#define HAVE_OPEN 1
#define HAVE_REALLOC 1
#define HAVE_STDARG_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRERROR 1
#define HAVE_STRINGS_H 1
#define HAVE_STRING_H 1
#define HAVE_STRNCASECMP 1
#define HAVE_STRNDUP 1
#define HAVE_SYSLOG_H 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_UNISTD_H 1
#define HAVE_VASPRINTF 1
#define HAVE_VPRINTF 1
#define HAVE_VSNPRINTF 1
#define HAVE_VSYSLOG 1
#define STDC_HEADERS 1
#define PACKAGE \"json-c\"
#define VERSION \"0.9\"
")
add_library(yoyo_json_c STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/json-c-0.9/arraylist.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/json-c-0.9/debug.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/json-c-0.9/json_object.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/json-c-0.9/json_tokener.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/json-c-0.9/json_util.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/json-c-0.9/linkhash.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/json-c-0.9/printbuf.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/jsonc_yoyo_glue.c"
)
target_include_directories(yoyo_json_c BEFORE PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/jsonc_gen"
    "${CMAKE_CURRENT_SOURCE_DIR}/json-c-0.9"
)
target_compile_definitions(yoyo_json_c PRIVATE _GNU_SOURCE)

# ----------------------------------------------------------------------------
# 6. giflib 5.0.5
# ----------------------------------------------------------------------------
add_library(yoyo_giflib STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/giflib-5.0.5/lib/dgif_lib.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/giflib-5.0.5/lib/egif_lib.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/giflib-5.0.5/lib/gif_err.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/giflib-5.0.5/lib/gif_font.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/giflib-5.0.5/lib/gif_hash.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/giflib-5.0.5/lib/gifalloc.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/giflib-5.0.5/lib/quantize.c"
)
target_include_directories(yoyo_giflib PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/giflib-5.0.5/lib"
)

# ----------------------------------------------------------------------------
# 7. PCRE 8.45 (8-bit static library)
# ----------------------------------------------------------------------------
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(PCRE_BUILD_PCRE8 ON CACHE BOOL "" FORCE)
set(PCRE_BUILD_PCRE16 OFF CACHE BOOL "" FORCE)
set(PCRE_BUILD_PCRE32 OFF CACHE BOOL "" FORCE)
set(PCRE_BUILD_PCRECPP OFF CACHE BOOL "" FORCE)
set(PCRE_BUILD_PCREGREP OFF CACHE BOOL "" FORCE)
set(PCRE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(PCRE_SUPPORT_UTF ON CACHE BOOL "" FORCE)
set(PCRE_SUPPORT_UNICODE_PROPERTIES ON CACHE BOOL "" FORCE)
set(PCRE_SUPPORT_LIBZ OFF CACHE BOOL "" FORCE)
set(PCRE_SUPPORT_LIBBZ2 OFF CACHE BOOL "" FORCE)
set(PCRE_SUPPORT_LIBREADLINE OFF CACHE BOOL "" FORCE)
set(PCRE_SUPPORT_LIBEDIT OFF CACHE BOOL "" FORCE)
add_subdirectory(pcre-8.45 EXCLUDE_FROM_ALL)

# ----------------------------------------------------------------------------
# 8. freealut 1.1.0 (compiled statically against embedded YYOpenAL)
# ----------------------------------------------------------------------------
add_library(yoyo_freealut STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/src/alutBufferData.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/src/alutCodec.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/src/alutError.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/src/alutInit.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/src/alutInputStream.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/src/alutLoader.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/src/alutOutputStream.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/src/alutUtil.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/src/alutVersion.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/src/alutWaveform.c"
)
target_include_directories(yoyo_freealut PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/freealut-1.1.0/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/al_shim"
)
target_compile_definitions(yoyo_freealut PRIVATE
    ALUT_BUILD_LIBRARY=1
    HAVE_STDINT_H=1
    HAVE_STAT=1
    HAVE_UNISTD_H=1
    HAVE_NANOSLEEP=1
    HAVE_TIME_H=1
    HAVE_SYS_TYPES_H=1
    HAVE_SYS_STAT_H=1
    HAVE___ATTRIBUTE__=1
    _POSIX_C_SOURCE=200112L
)

# ----------------------------------------------------------------------------
# 9. libzip 0.9.3 (exact 28-byte zip_stat ABI matching Run_Command.cpp)
# ----------------------------------------------------------------------------
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/libzip_gen/config.h" "
#define HAVE_FSEEKO 1
#define HAVE_FTELLO 1
#define HAVE_MKSTEMP 1
#define HAVE_UNISTD_H 1
#define HAVE_STDINT_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_STRINGS_H 1
#define HAVE_STRING_H 1
#define HAVE_STDLIB_H 1
#define PACKAGE \"libzip\"
#define VERSION \"0.9.3\"
")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/libzip_gen/zip_err_str.c" "
#include \"zipint.h\"
const char * const _zip_err_str[] = {
    \"No error\",
    \"Multi-disk zip archives not supported\",
    \"Renaming temporary file failed\",
    \"Closing zip archive failed\",
    \"Seek error\",
    \"Read error\",
    \"Write error\",
    \"CRC error\",
    \"Containing zip archive was closed\",
    \"No such file\",
    \"File already exists\",
    \"Can't open file\",
    \"Failure to create temporary file\",
    \"Zlib error\",
    \"Malloc failure\",
    \"Entry has been changed\",
    \"Compression method not supported\",
    \"Premature EOF\",
    \"Invalid argument\",
    \"Not a zip archive\",
    \"Internal error\",
    \"Zip archive inconsistent\",
    \"Can't remove file\",
    \"Entry has been deleted\",
};
const int _zip_nerr_str = sizeof(_zip_err_str)/sizeof(_zip_err_str[0]);
const int _zip_err_type[] = {
    ZIP_ET_NONE, ZIP_ET_NONE, ZIP_ET_SYS, ZIP_ET_SYS, ZIP_ET_SYS,
    ZIP_ET_SYS, ZIP_ET_SYS, ZIP_ET_NONE, ZIP_ET_NONE, ZIP_ET_NONE,
    ZIP_ET_NONE, ZIP_ET_SYS, ZIP_ET_SYS, ZIP_ET_ZLIB, ZIP_ET_NONE,
    ZIP_ET_NONE, ZIP_ET_NONE, ZIP_ET_NONE, ZIP_ET_NONE, ZIP_ET_NONE,
    ZIP_ET_NONE, ZIP_ET_NONE, ZIP_ET_SYS, ZIP_ET_NONE,
};
")
file(GLOB YOYO_LIBZIP_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/libzip-0.9.3/lib/zip_*.c"
)
list(APPEND YOYO_LIBZIP_SOURCES
    "${CMAKE_CURRENT_BINARY_DIR}/libzip_gen/zip_err_str.c"
)
add_library(yoyo_libzip STATIC ${YOYO_LIBZIP_SOURCES})
target_include_directories(yoyo_libzip BEFORE PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/libzip_gen"
    "${CMAKE_CURRENT_SOURCE_DIR}/libzip-0.9.3/lib"
)
target_compile_definitions(yoyo_libzip PRIVATE _GNU_SOURCE)

# ----------------------------------------------------------------------------
# Aggregate target for all vendored upstream third-party libraries
# ----------------------------------------------------------------------------
add_library(yoyo_third_party_libs INTERFACE)
target_link_libraries(yoyo_third_party_libs INTERFACE
    yoyo_liquidfun
    yoyo_spine_c
    yoyo_tremor
    yoyo_ogg
    yoyo_json_c
    yoyo_giflib
    pcre
    yoyo_freealut
    yoyo_libzip
)
