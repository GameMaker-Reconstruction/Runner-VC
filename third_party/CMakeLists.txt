# ============================================================================
# GameMaker Studio 1.4.9999 Runner — Upstream Third-Party Libraries (i386/x86)
# Cross-platform static archives shared by Linux i386 and Win32 x86 builds:
#   1. LiquidFun 0.9.0   (Box2D + particles)
#   2. Spine-C 3.4.02    (skeletal animation runtime)
#   3. libogg 1.3.5      (Ogg bitstream framing)
#   4. Tremor            (fixed-point Ogg Vorbis decoder, 4-arg ov_read)
#   5. json-c 0.9        (legacy JSON API used by DSMap/JS)
#   6. giflib 5.0.5      (1-arg DGifCloseFile + EGifGCBToExtension)
#   7. PCRE 8.45         (8-bit RegExp engine for Files/Javascript)
#   8. freealut 1.1.0    (compiled directly against embedded YYOpenAL)
#   9. libzip 0.9.3      (exact 28-byte zip_stat ABI)
# Additional upstream static archives built on Win32 (system libs on Linux):
#  10. zlib 1.3.1
#  11. libpng 1.6.43
#  12. libjpeg 9e
#  13. freetype 2.8
# ============================================================================

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-w)
elseif(MSVC)
    add_compile_options(/W0)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE)
endif()

# ----------------------------------------------------------------------------
# Bundled libraries: zlib (Win32) and libpng, libjpeg, freetype 2.8 (Win32/Apple)
# ----------------------------------------------------------------------------
if(WIN32)
    # 10. zlib 1.3.1
    add_library(yoyo_zlib STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/adler32.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/compress.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/crc32.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/deflate.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/gzclose.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/gzlib.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/gzread.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/gzwrite.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/infback.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/inffast.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/inflate.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/inftrees.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/trees.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/uncompr.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1/zutil.c"
    )
    target_include_directories(yoyo_zlib PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/zlib-1.3.1"
    )
endif()

if(WIN32 OR APPLE)
    # 11. libpng 1.6.43
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/scripts/pnglibconf.h.prebuilt"
        "${CMAKE_CURRENT_BINARY_DIR}/png_gen/pnglibconf.h"
        COPYONLY
    )
    add_library(yoyo_libpng STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/png.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngerror.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngget.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngmem.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngpread.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngread.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngrio.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngrtran.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngrutil.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngset.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngtrans.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngwio.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngwrite.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngwtran.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43/pngwutil.c"
    )
    target_include_directories(yoyo_libpng PUBLIC
        "${CMAKE_CURRENT_BINARY_DIR}/png_gen"
        "${CMAKE_CURRENT_SOURCE_DIR}/libpng-1.6.43"
    )
    if(WIN32)
        target_link_libraries(yoyo_libpng PUBLIC yoyo_zlib)
    else()
        target_compile_definitions(yoyo_libpng PRIVATE PNG_ARM_NEON_OPT=0)
        target_link_libraries(yoyo_libpng PUBLIC z)
    endif()

    # 12. libjpeg 9e
    if(WIN32)
        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jconfig.vc"
            "${CMAKE_CURRENT_BINARY_DIR}/jpeg_gen/jconfig.h"
            COPYONLY
        )
    else()
        file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/jpeg_gen/jconfig.h" "
#define HAVE_PROTOTYPES 1
#define HAVE_UNSIGNED_CHAR 1
#define HAVE_UNSIGNED_SHORT 1
#undef CHAR_IS_UNSIGNED
#define HAVE_STDDEF_H 1
#define HAVE_STDLIB_H 1
#undef NEED_BSD_STRINGS
#undef NEED_SYS_TYPES_H
#undef NEED_FAR_POINTERS
#undef NEED_SHORT_EXTERNAL_NAMES
#undef INCOMPLETE_TYPES_BROKEN
#ifdef JPEG_INTERNALS
#undef RIGHT_SHIFT_IS_UNSIGNED
#endif
")
    endif()
    add_library(yoyo_libjpeg STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jaricom.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcapimin.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcapistd.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcarith.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jccoefct.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jccolor.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcdctmgr.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jchuff.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcinit.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcmainct.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcmarker.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcmaster.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcomapi.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcparam.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcprepct.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jcsample.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jctrans.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdapimin.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdapistd.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdarith.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdatadst.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdatasrc.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdcoefct.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdcolor.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jddctmgr.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdhuff.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdinput.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdmainct.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdmarker.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdmaster.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdmerge.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdpostct.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdsample.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jdtrans.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jerror.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jfdctflt.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jfdctfst.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jfdctint.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jidctflt.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jidctfst.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jidctint.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jmemmgr.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jmemnobs.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jquant1.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jquant2.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e/jutils.c"
    )
    target_include_directories(yoyo_libjpeg PUBLIC
        "${CMAKE_CURRENT_BINARY_DIR}/jpeg_gen"
        "${CMAKE_CURRENT_SOURCE_DIR}/libjpeg-9e"
    )

    # 13. FreeType 2.8 (exact module set embedded in YoYo.lib)
    set(FT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/freetype-2.8")
    add_library(yoyo_freetype STATIC
        "${FT_ROOT}/src/autofit/autofit.c"
        "${FT_ROOT}/src/base/ftbase.c"
        "${FT_ROOT}/src/base/ftbbox.c"
        "${FT_ROOT}/src/base/ftbitmap.c"
        "${FT_ROOT}/src/base/ftdebug.c"
        "${FT_ROOT}/src/base/ftfntfmt.c"
        "${FT_ROOT}/src/base/ftfstype.c"
        "${FT_ROOT}/src/base/ftgasp.c"
        "${FT_ROOT}/src/base/ftglyph.c"
        "${FT_ROOT}/src/base/ftgxval.c"
        "${FT_ROOT}/src/base/ftinit.c"
        "${FT_ROOT}/src/base/ftlcdfil.c"
        "${FT_ROOT}/src/base/ftmm.c"
        "${FT_ROOT}/src/base/ftotval.c"
        "${FT_ROOT}/src/base/ftpatent.c"
        "${FT_ROOT}/src/base/ftpfr.c"
        "${FT_ROOT}/src/base/ftstroke.c"
        "${FT_ROOT}/src/base/ftsynth.c"
        "${FT_ROOT}/src/base/ftsystem.c"
        "${FT_ROOT}/src/base/fttype1.c"
        "${FT_ROOT}/src/base/ftwinfnt.c"
        "${FT_ROOT}/src/bdf/bdf.c"
        "${FT_ROOT}/src/cache/ftcache.c"
        "${FT_ROOT}/src/cff/cff.c"
        "${FT_ROOT}/src/cid/type1cid.c"
        "${FT_ROOT}/src/gzip/ftgzip.c"
        "${FT_ROOT}/src/lzw/ftlzw.c"
        "${FT_ROOT}/src/pcf/pcf.c"
        "${FT_ROOT}/src/pfr/pfr.c"
        "${FT_ROOT}/src/psaux/psaux.c"
        "${FT_ROOT}/src/pshinter/pshinter.c"
        "${FT_ROOT}/src/psnames/psmodule.c"
        "${FT_ROOT}/src/raster/raster.c"
        "${FT_ROOT}/src/sfnt/sfnt.c"
        "${FT_ROOT}/src/smooth/smooth.c"
        "${FT_ROOT}/src/truetype/truetype.c"
        "${FT_ROOT}/src/type1/type1.c"
        "${FT_ROOT}/src/type42/type42.c"
        "${FT_ROOT}/src/winfonts/winfnt.c"
    )
    target_include_directories(yoyo_freetype PUBLIC
        "${FT_ROOT}/include"
    )
    target_compile_definitions(yoyo_freetype PRIVATE FT2_BUILD_LIBRARY)
    if(APPLE)
        target_compile_definitions(yoyo_freetype PRIVATE FT_CONFIG_OPTION_SYSTEM_ZLIB)
        target_link_libraries(yoyo_freetype PUBLIC z)
    endif()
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
if(WIN32)
    target_compile_definitions(yoyo_tremor PRIVATE HAVE_ALLOCA=1)
else()
    target_compile_definitions(yoyo_tremor PRIVATE HAVE_ALLOCA=1 HAVE_ALLOCA_H=1)
endif()
target_link_libraries(yoyo_tremor PUBLIC yoyo_ogg)

# ----------------------------------------------------------------------------
# 5. json-c 0.9
# ----------------------------------------------------------------------------
if(WIN32)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/jsonc_gen/config.h" "
#define HAVE_FCNTL_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_LIMITS_H 1
#define HAVE_MALLOC 1
#define HAVE_MEMORY_H 1
#define HAVE_REALLOC 1
#define HAVE_STDARG_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRERROR 1
#define HAVE_STRING_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_VPRINTF 1
#define HAVE_VSNPRINTF 1
#define STDC_HEADERS 1
#define PACKAGE \"json-c\"
#define VERSION \"0.9\"
#define strncasecmp _strnicmp
#define strcasecmp _stricmp
")
else()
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
endif()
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
if(NOT WIN32)
    target_compile_definitions(yoyo_json_c PRIVATE _GNU_SOURCE)
endif()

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
if(WIN32)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/giflib_win32_shim/unistd.h" "#include <io.h>\n")
    target_include_directories(yoyo_giflib PRIVATE
        "${CMAKE_CURRENT_BINARY_DIR}/giflib_win32_shim"
    )
endif()
if(MSVC)
    target_compile_definitions(yoyo_giflib PRIVATE S_IREAD=_S_IREAD S_IWRITE=_S_IWRITE)
endif()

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
    "${CMAKE_CURRENT_SOURCE_DIR}/al_shim/AL"
)
if(WIN32)
    target_compile_definitions(yoyo_freealut PRIVATE
        ALUT_BUILD_LIBRARY=1
        HAVE_STDINT_H=1
        HAVE_BASETSD_H=1
        HAVE_STAT=1
        HAVE_SLEEP=1
        HAVE_WINDOWS_H=1
        HAVE_TIME_H=1
        HAVE_SYS_TYPES_H=1
        HAVE_SYS_STAT_H=1
    )
elseif(APPLE)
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
        _DARWIN_C_SOURCE=1
    )
else()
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
        _GNU_SOURCE=1
    )
endif()

# ----------------------------------------------------------------------------
# 9. libzip 0.9.3 (exact 28-byte zip_stat ABI matching Run_Command.cpp)
# ----------------------------------------------------------------------------
if(WIN32)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/libzip_gen/config.h" "
#include <io.h>
#include <process.h>
#define HAVE_MOVEFILEEXA 1
#define HAVE_STDINT_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_STRING_H 1
#define HAVE_STDLIB_H 1
#define PACKAGE \"libzip\"
#define VERSION \"0.9.3\"
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif
typedef int pid_t;
typedef int mode_t;
#define getpid _getpid
#define umask _umask
#define chmod _chmod
#define open _open
#define close _close
#define read _read
#define write _write
#define strdup _strdup
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/libzip_gen/mkstemp_win32.c" "
#include \"config.h\"
#include \"${CMAKE_CURRENT_SOURCE_DIR}/libzip-0.9.3/lib/mkstemp.c\"
")
else()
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
endif()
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
if(WIN32)
    list(APPEND YOYO_LIBZIP_SOURCES
        "${CMAKE_CURRENT_BINARY_DIR}/libzip_gen/mkstemp_win32.c"
    )
endif()
add_library(yoyo_libzip STATIC ${YOYO_LIBZIP_SOURCES})
target_include_directories(yoyo_libzip BEFORE PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/libzip_gen"
    "${CMAKE_CURRENT_SOURCE_DIR}/libzip-0.9.3/lib"
)
if(WIN32)
    target_compile_definitions(yoyo_libzip PUBLIC ZIP_STATIC)
    target_link_libraries(yoyo_libzip PUBLIC yoyo_zlib)
else()
    target_compile_definitions(yoyo_libzip PRIVATE _GNU_SOURCE)
endif()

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
if(WIN32)
    target_link_libraries(yoyo_third_party_libs INTERFACE
        yoyo_zlib
        yoyo_libpng
        yoyo_libjpeg
        yoyo_freetype
    )
elseif(APPLE)
    target_link_libraries(yoyo_third_party_libs INTERFACE
        yoyo_libpng
        yoyo_libjpeg
        yoyo_freetype
    )
endif()
