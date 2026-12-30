cmake_minimum_required(VERSION 3.16)
project(RunnerVC LANGUAGES C CXX)

if(APPLE)
    enable_language(OBJC OBJCXX)
endif()

option(YOYO_FORCE_M32 "Compile as 32-bit i386 (Linux only)" ON)
option(YOYO_USE_OPENSSL_RECEIPT "Use OpenSSL PKCS7 for Mac App Store receipt validation" OFF)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
if(APPLE)
    set(CMAKE_OBJCXX_STANDARD 11)
    set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
    set(CMAKE_OBJCXX_EXTENSIONS ON)
endif()

if(WIN32)
    if(DEFINED ENV{DXSDK_DIR} AND EXISTS "$ENV{DXSDK_DIR}/Include/d3dx9.h")
        set(YOYO_DXSDK_DIR "$ENV{DXSDK_DIR}")
    elseif(EXISTS "C:/Program Files (x86)/Microsoft DirectX SDK (June 2010)/Include/d3dx9.h")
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
elseif(APPLE)
    add_compile_options(
        -Wno-write-strings
        -Wno-deprecated-declarations
        -Wno-unused-parameter
        $<$<COMPILE_LANGUAGE:CXX,OBJCXX>:-Wno-invalid-offsetof>
        $<$<COMPILE_LANGUAGE:OBJC,OBJCXX>:-fno-objc-arc>
    )

    add_compile_definitions(
        __MACOSX__
        GL_SILENCE_DEPRECATION
        USE_YYOPENAL
        USE_FREETYPE
    )
    if(YOYO_USE_OPENSSL_RECEIPT)
        add_compile_definitions(USE_OPENSSL_RECEIPT)
    endif()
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

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)
if(WIN32)
    include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/Win32)
    if(YOYO_DXSDK_DIR)
        include_directories("${YOYO_DXSDK_DIR}/Include")
    endif()
elseif(APPLE)
    include_directories(
        ${CMAKE_CURRENT_SOURCE_DIR}/src/Mac_Runner
        ${CMAKE_CURRENT_SOURCE_DIR}/src/Mac_Runner/Mac
    )
endif()

include_directories(
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/giflib-5.0.5/lib"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libzip-0.9.3/lib"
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
elseif(APPLE)
    include_directories(
        "${CMAKE_CURRENT_BINARY_DIR}/third_party/png_gen"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libpng-1.6.43"
        "${CMAKE_CURRENT_BINARY_DIR}/third_party/jpeg_gen"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libjpeg-9e"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/freetype-2.8/include"
    )
elseif(EXISTS "/usr/include/freetype2")
    include_directories("/usr/include/freetype2")
endif()

add_subdirectory(third_party)

# ============================================================================
# Runner Sources
# ============================================================================

set(RUNNER_SOURCES
    # Entry & Platform Core
    src/GameMaker.cpp
    src/Platform/CRC.cpp
    src/Platform/Matrix.cpp
    src/Platform/MemoryManager.cpp
    src/Platform/RingBuffer.cpp
    src/Platform/SMemoryArray.cpp
    src/Platform/Vector3.cpp

    # Base, LLVM & Platform Abstraction
    src/Files/Base/Common.cpp
    src/Files/Base/IniFile.cpp
    src/Files/Base/Utils.cpp
    src/Files/Base/VCL.cpp
    src/Files/LLVM/LLVM.cpp
    src/Files/LLVM/Ref.cpp
    src/Files/Platform/RomDisk.cpp
    src/Files/Platform/TBitmap.cpp
    src/Files/Platform/TFont.cpp

    # Object Model, Events, Variables & Instances
    src/Files/Event/Event_Action.cpp
    src/Files/Event/Event_Class.cpp
    src/Files/Event/Event_Main.cpp
    src/Files/Event/Event_Name.cpp
    src/Files/Object/Object_Class.cpp
    src/Files/Object/Object_Lists.cpp
    src/Files/Object/Object_Main.cpp
    src/Files/Variable/Variable_BuiltIn.cpp
    src/Files/Variable/Variable_Class.cpp
    src/Files/Variable/Variable_Main.cpp
    src/Files/Instance/Instance_Class.cpp

    # Runner, WAD/IFF Loading, I/O & Buffers
    src/Files/Runner/Runner_Form.cpp
    src/Files/Runner/Runner_Splash.cpp
    src/Files/Option/Option_Main.cpp
    src/Files/Language/Language_Manager.cpp
    src/Files/IO/Gamepad_Class.cpp
    src/Files/IO/IO_Main.cpp
    src/Files/IO/LoadSaveFOpen.cpp
    src/Files/Buffer/Buffer_Fast.cpp
    src/Files/Buffer/Buffer_Manager.cpp
    src/Files/Buffer/Buffer_Network.cpp
    src/Files/Buffer/Buffer_Standard.cpp
    src/Files/Buffer/Buffer_Vertex.cpp
    src/Files/Buffer/IBuffer.cpp

    # Resources & Rooms
    src/Files/Script/Script_Class.cpp
    src/Files/Script/Script_Main.cpp
    src/Files/TimeLine/TimeLine_Class.cpp
    src/Files/TimeLine/TimeLine_Main.cpp
    src/Files/Path/Path_Class.cpp
    src/Files/Path/Path_Main.cpp
    src/Files/Background/Background_Class.cpp
    src/Files/Background/Background_Main.cpp
    src/Files/Font/Font_Class.cpp
    src/Files/Font/Font_Main.cpp
    src/Files/Sprite/Sprite_Class.cpp
    src/Files/Sprite/Sprite_Main.cpp
    src/Files/Room/Room_Class.cpp
    src/Files/Room/Room_Draw.cpp
    src/Files/Room/Room_Layers.cpp
    src/Files/Room/Room_Main.cpp

    # GML Bytecode VM & Main Loop
    src/Files/Code/Code_Constant.cpp
    src/Files/Code/Code_Error.cpp
    src/Files/Code/Code_Function.cpp
    src/Files/Code/Code_Main.cpp
    src/Files/Code/Code_Variable.cpp
    src/Files/Code/VMBuffer.cpp
    src/Files/Code/VM_Disasm.cpp
    src/Files/Code/VM_Exec.cpp
    src/Files/Run/Run_Command.cpp
    src/Files/Run/Run_Global.cpp
    src/Files/Run/Run_Handle_Collision.cpp
    src/Files/Run/Run_Handle_Interaction.cpp
    src/Files/Run/Run_Handle_Others.cpp
    src/Files/Run/Run_LoadSave.cpp
    src/Files/Run/Run_Main.cpp
    src/Files/Run/Run_Score.cpp

    # Graphics, Shaders, Vertex, Particles & Spine Animation
    src/Files/Graphics_API/GraphicsRecorder.cpp
    src/Files/Graphics_API/Graphics_Perf.cpp
    src/Files/Graphics_API/JPEG_Main.cpp
    src/Files/Graphics_API/PNG_Main.cpp
    src/Files/Graphics/Graphics_3D.cpp
    src/Files/Graphics/Graphics_3D_Model.cpp
    src/Files/Graphics/Graphics_Bitmap32.cpp
    src/Files/Graphics/Graphics_D3D.cpp
    src/Files/Graphics/Graphics_D3DX.cpp
    src/Files/Graphics/Graphics_Draw.cpp
    src/Files/Graphics/Graphics_Support.cpp
    src/Files/Graphics/Graphics_Surface.cpp
    src/Files/Graphics/Graphics_Text.cpp
    src/Files/Graphics/Graphics_Texture.cpp
    src/Files/Graphics/Graphics_Transition.cpp
    src/Files/Graphics/Graphics_Window.cpp
    src/Files/Graphics/PrimBuilder.cpp
    src/Files/Shader/Shader_Class.cpp
    src/Files/Shader/Shader_Main.cpp
    src/Files/Vertex/Vertex_Class.cpp
    src/Files/Vertex/Vertex_Manager.cpp
    src/Files/Particle/Particle_Effect.cpp
    src/Files/Particle/Particle_Main.cpp
    src/Files/Animation/SkeletonAnimation_Class.cpp

    # Support, Motion, Extension, Trigger, Action, Debug, Steam & IAP
    src/Files/Support/Support_Color.cpp
    src/Files/Support/Support_DLL.cpp
    src/Files/Support/Support_Data_Structures.cpp
    src/Files/Support/Support_MD5.cpp
    src/Files/Support/Support_SHA1.cpp
    src/Files/Support/Support_Stream.cpp
    src/Files/Support/Support_Timing.cpp
    src/Files/Support/Support_Various.cpp
    src/Files/Motion/Motion_Grid.cpp
    src/Files/Motion/Motion_Potential.cpp
    src/Files/Extension/Extension_Class.cpp
    src/Files/Extension/Extension_Main.cpp
    src/Files/Trigger/Trigger_Class.cpp
    src/Files/Trigger/Trigger_Main.cpp
    src/Files/Action/Action_Class.cpp
    src/Files/Debug/Debug_GameData.cpp
    src/Files/Debug/Debug_NetworkInterface.cpp
    src/Files/Debug/InputQuery.cpp
    src/Files/Debug/Profiler.cpp
    src/Files/Steam/steam_apps.cpp
    src/Files/Steam/steam_friends.cpp
    src/Files/Steam/steam_funcs.cpp
    src/Files/Steam/steam_init.cpp
    src/Files/Steam/steam_remotestorage.cpp
    src/Files/Steam/steam_screenshots.cpp
    src/Files/Steam/steam_ugc.cpp
    src/Files/Steam/steam_user.cpp
    src/Files/Steam/steam_userstats.cpp
    src/Files/IAP/IAPProduct_Class.cpp
    src/Files/IAP/IAPPurchase_Class.cpp

    # Physics & Networking
    src/Files/Physics/PhysicsContactListener.cpp
    src/Files/Physics/PhysicsContactStack.cpp
    src/Files/Physics/PhysicsFixture_Class.cpp
    src/Files/Physics/PhysicsJoint_Class.cpp
    src/Files/Physics/PhysicsObject_Class.cpp
    src/Files/Physics/PhysicsWorldDebugRender.cpp
    src/Files/Physics/PhysicsWorld_Class.cpp
    src/Files/Networking/Networking_Manager.cpp
    src/Files/Networking/yyServer.cpp
    src/Files/Networking/yySocket.cpp

    # Audio & YYOpenAL Mixer
    src/Files/Sound/Audio_Emitter.cpp
    src/Files/Sound/Audio_Group.cpp
    src/Files/Sound/Audio_Listener.cpp
    src/Files/Sound/Audio_Main.cpp
    src/Files/Sound/Audio_Noise.cpp
    src/Files/Sound/Audio_Ogg.cpp
    src/Files/Sound/CSound.cpp
    src/Files/Sound/OggChannel.cpp
    src/Files/Sound/OggStream.cpp
    src/Files/Sound/OggThread.cpp
    src/Files/Sound/Sound_DirectX.cpp
    src/Files/Sound/Sound_Main.cpp
    src/Files/Sound/OpenAL/SoundHardware.cpp
    src/Files/Sound/YYOpenAL/ALbuffer.cpp
    src/Files/Sound/YYOpenAL/ALc.cpp
    src/Files/Sound/YYOpenAL/ALCdevice.cpp
    src/Files/Sound/YYOpenAL/ALCdevice_null.cpp
    src/Files/Sound/YYOpenAL/ALconfig.cpp
    src/Files/Sound/YYOpenAL/ALcontext.cpp
    src/Files/Sound/YYOpenAL/ALdrawdebug.cpp
    src/Files/Sound/YYOpenAL/ALlistener.cpp
    src/Files/Sound/YYOpenAL/ALsource.cpp
    src/Files/Sound/YYOpenAL/ALu.cpp
    src/Files/Sound/YYOpenAL/MixToMono/ALmixMono16ToMono.cpp
    src/Files/Sound/YYOpenAL/MixToMono/ALmixMono8ToMono.cpp
    src/Files/Sound/YYOpenAL/MixToMono/ALmixMonoFloatToMono.cpp
    src/Files/Sound/YYOpenAL/MixToMono/ALmixStereo16ToMono.cpp
    src/Files/Sound/YYOpenAL/MixToMono/ALmixStereo8ToMono.cpp
    src/Files/Sound/YYOpenAL/MixToMono/ALmixStereoFloatToMono.cpp
    src/Files/Sound/YYOpenAL/MixToMono/ALmixTablesMono.cpp
    src/Files/Sound/YYOpenAL/MixToStereo/ALmixMono16ToStereo.cpp
    src/Files/Sound/YYOpenAL/MixToStereo/ALmixMono8ToStereo.cpp
    src/Files/Sound/YYOpenAL/MixToStereo/ALmixMonoFloatToStereo.cpp
    src/Files/Sound/YYOpenAL/MixToStereo/ALmixStereo16ToStereo.cpp
    src/Files/Sound/YYOpenAL/MixToStereo/ALmixStereo8ToStereo.cpp
    src/Files/Sound/YYOpenAL/MixToStereo/ALmixStereoFloatToStereo.cpp
    src/Files/Sound/YYOpenAL/MixToStereo/ALmixTablesStereo.cpp
    src/Files/Sound/YYOpenAL/MixTo71/ALmixMono16To71.cpp
    src/Files/Sound/YYOpenAL/MixTo71/ALmixMono8To71.cpp
    src/Files/Sound/YYOpenAL/MixTo71/ALmixMonoFloatTo71.cpp
    src/Files/Sound/YYOpenAL/MixTo71/ALmixStereo16To71.cpp
    src/Files/Sound/YYOpenAL/MixTo71/ALmixStereo8To71.cpp
    src/Files/Sound/YYOpenAL/MixTo71/ALmixStereoFloatTo71.cpp
    src/Files/Sound/YYOpenAL/MixTo71/ALmixTables71.cpp

    # GML Standard Library & Embedded Javascript Runtime
    src/Files/Function/Function_3D.cpp
    src/Files/Function/Function_Action.cpp
    src/Files/Function/Function_Data_Structures.cpp
    src/Files/Function/Function_File.cpp
    src/Files/Function/Function_Game.cpp
    src/Files/Function/Function_Gamepad.cpp
    src/Files/Function/Function_Graphics.cpp
    src/Files/Function/Function_IAP.cpp
    src/Files/Function/Function_Interaction.cpp
    src/Files/Function/Function_Math.cpp
    src/Files/Function/Function_Metro.cpp
    src/Files/Function/Function_Misc.cpp
    src/Files/Function/Function_Particles.cpp
    src/Files/Function/Function_Physics.cpp
    src/Files/Function/Function_Push.cpp
    src/Files/Function/Function_Resource.cpp
    src/Files/Function/Function_Sound.cpp
    src/Files/Function/Function_Steam.cpp
    src/Files/Function/YoYo_Functions.cpp
    src/Files/Javascript/Javascript.cpp
)

if(WIN32)
    list(APPEND RUNNER_SOURCES
        src/Win32/GameMakerM.cpp
        src/Win32/Runner.rc
        src/RomFileData.cpp
        src/Platform/Win32/MemoryManagerInitM.cpp
        src/Platform/Win32/MemTrace.cpp
        src/Platform/Win32/MemTraceSys.cpp
        src/Platform/Win32/ProfileM.cpp
        src/Platform/Win32/ThreadM.cpp
        src/Platform/Win32/mutexM.cpp
        src/Files/Base/Win32/ConsoleM.cpp
        src/Files/Base/Win32/InitFileM.cpp
        src/Files/Base/Win32/UtilsM.cpp
        src/Files/Platform/Win32/TFontM.cpp
        src/Files/Platform/Win32/TFormM.cpp
        src/Files/Runner/Win32/Runner_FormM.cpp
        src/Files/IO/Win32/DirectInput.cpp
        src/Files/IO/Win32/GamepadM.cpp
        src/Files/IO/Win32/IO_MainM.cpp
        src/Files/IO/Win32/LoadSave.cpp
        src/Files/Font/Win32/Font_ClassM.cpp
        src/Files/Code/Win32/Code_ErrorM.cpp
        src/Files/Run/Win32/Run_Handle_InteractionM.cpp
        src/Files/Run/Win32/Run_ScoreM.cpp
        src/Files/Graphics/Win32/Graphics_WindowM.cpp
        src/Files/Graphics_API/Win32/GraphicsM.cpp
        src/Files/Graphics_API/Win32/GraphicsRecorderM.cpp
        src/Files/Graphics_API/Win32/Graphics_DisplayM.cpp
        src/Files/Graphics_API/Win32/Graphics_FunctionsM.cpp
        src/Files/Graphics_API/Win32/LightM.cpp
        src/Files/Graphics_API/Win32/MaterialsM.cpp
        src/Files/Graphics_API/Win32/ShaderM.cpp
        src/Files/Graphics_API/Win32/TexturesM.cpp
        src/Files/Graphics_API/Win32/VertexBuilderM.cpp
        src/Files/Graphics_API/Win32/VertexFormatM.cpp
        src/Files/Graphics_API/Win32/VidMemViaWMI.cpp
        src/Files/Support/Win32/Support_CDM.cpp
        src/Files/Support/Win32/Support_DLLM.cpp
        src/Files/Support/Win32/Support_FileM.cpp
        src/Files/Support/Win32/Support_VariousM.cpp
        src/Files/Sound/Win32/MP3.cpp
        src/Files/Sound/YYOpenAL/Win32/ALCdevice_dsound.cpp
        src/Files/Networking/Winsock/yySocketM.cpp
        src/Files/Debug/Win32/InputQueryM.cpp
        src/Files/Function/Win32/Function_FileM.cpp
        src/Files/Function/Win32/Function_IAPM.cpp
        src/Files/Function/Win32/Function_InteractionM.cpp
        src/Files/Function/Win32/Function_MiscM.cpp
        src/Files/Function/Win32/YoYo_FunctionsM.cpp
    )

    add_executable(Runner WIN32 ${RUNNER_SOURCES})
    target_include_directories(Runner PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Win32"
    )
    if(YOYO_DXSDK_DIR)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            target_link_directories(Runner PRIVATE "${YOYO_DXSDK_DIR}/Lib/x64")
        else()
            target_link_directories(Runner PRIVATE "${YOYO_DXSDK_DIR}/Lib/x86")
        endif()
    endif()
    target_link_libraries(Runner PRIVATE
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
    if(MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4)
        target_link_options(Runner PRIVATE "/SAFESEH:NO")
    endif()
elseif(APPLE)
    list(APPEND RUNNER_SOURCES
        src/Mac/GameMakerM.cpp
        src/Mac/misc.mm
        src/iPad_RomFileData.cpp
        src/Platform/Mac/MemoryManagerInitM.cpp
        src/Platform/Mac/ProfileM.cpp
        src/Platform/Mac/ThreadM.cpp
        src/Platform/Mac/mutexM.cpp
        src/Mac_Runner/main.m
        src/Mac_Runner/Mac_RunnerAppDelegate.mm
        src/Mac_Runner/InterfaceFuncs.m
        src/Mac_Runner/LoginPanel.mm
        src/Mac_Runner/DownloadView.m
        src/Mac_Runner/MessageView.m
        src/Mac_Runner/QuestionView.m
        src/Mac_Runner/validatereceipt.m
        src/Mac_Runner/Connectivity/NetAvailability.m
        src/Mac_Runner/Mac/DownloadSettings.m
        src/Mac_Runner/Mac/Encrypt.mm
        src/Mac_Runner/Mac/GLRenderTarget.mm
        src/Mac_Runner/Mac/Reachability.m
        src/Mac_Runner/Mac/YYGLView.mm
        src/Mac_Runner/Mac/YYOpenGLUtility.mm
        src/Mac_Runner/Mac/PVRTDecompression/PVRTDecompress.cpp
        src/Mac_Runner/Mac/PVRTDecompression/PVRTTexture.cpp
        src/Mac_Runner/SBJSON/NSObject+SBJSON.m
        src/Mac_Runner/SBJSON/NSString+SBJSON.m
        src/Mac_Runner/SBJSON/SBJSON.m
        src/Mac_Runner/SBJSON/SBJsonBase.m
        src/Mac_Runner/SBJSON/SBJsonParser.m
        src/Mac_Runner/SBJSON/SBJsonWriter.m
        src/Mac_Runner/UDID/NSString+SHA1.m
        src/Mac_Runner/UDID/UDID.m
        src/iPad_Runner/AllSeeingEye/ASIDataCompressor.m
        src/iPad_Runner/AllSeeingEye/ASIDataDecompressor.m
        src/iPad_Runner/AllSeeingEye/ASIDownloadCache.m
        src/iPad_Runner/AllSeeingEye/ASIFormDataRequest.m
        src/iPad_Runner/AllSeeingEye/ASIHTTPRequest.m
        src/iPad_Runner/AllSeeingEye/ASIInputStream.m
        src/iPad_Runner/AllSeeingEye/ASINetworkQueue.m
        src/Files/Base/Mac/ConsoleM.cpp
        src/Files/Base/Mac/InitFileM.cpp
        src/Files/Base/Mac/UtilsM.mm
        src/Files/Platform/Mac/TFontM.cpp
        src/Files/Platform/Mac/TFormM.cpp
        src/Files/Runner/Mac/Runner_FormM.cpp
        src/Files/Runner/Mac/Runner_LoadM.cpp
        src/Files/Runner/Mac/Runner_LogoM.cpp
        src/Files/IO/Mac/GamepadM.cpp
        src/Files/IO/Mac/IOSGamepad.mm
        src/Files/IO/Mac/IO_MainM.cpp
        src/Files/IO/Mac/LoadSave.cpp
        src/Files/Font/Mac/Font_ClassM.mm
        src/Files/Sprite/iPad/Sprite_ClassM.cpp
        src/Files/Code/iPad/Code_ErrorM.cpp
        src/Files/DPlay/iPad/DPlay_Main.cpp
        src/Files/Run/iPad/Run_Handle_InteractionM.cpp
        src/Files/Run/iPad/Run_ScoreM.cpp
        src/Files/Graphics/Mac/Graphics_WindowM.cpp
        src/Files/Graphics_API/CommonOpenGL/GraphicsM.cpp
        src/Files/Graphics_API/CommonOpenGL/GraphicsRecorderM.cpp
        src/Files/Graphics_API/CommonOpenGL/Graphics_DisplayM.cpp
        src/Files/Graphics_API/CommonOpenGL/Graphics_FunctionsM.cpp
        src/Files/Graphics_API/CommonOpenGL/LightM.cpp
        src/Files/Graphics_API/CommonOpenGL/MaterialsM.cpp
        src/Files/Graphics_API/CommonOpenGL/ShaderM.cpp
        src/Files/Graphics_API/CommonOpenGL/ShaderManagerM.cpp
        src/Files/Graphics_API/CommonOpenGL/TexturesM.cpp
        src/Files/Graphics_API/CommonOpenGL/VertexBuilderM.cpp
        src/Files/Graphics_API/CommonOpenGL/Shaders/PixelShaderSource.cpp
        src/Files/Graphics_API/CommonOpenGL/Shaders/VertexShaderSource.cpp
        src/Files/Support/Mac/Support_CDM.cpp
        src/Files/Support/Mac/Support_DLLM.cpp
        src/Files/Support/Mac/Support_FileM.cpp
        src/Files/Support/Mac/Support_VariousM.cpp
        src/Files/Sound/Mac/SoundCore.mm
        src/Files/Sound/YYOpenAL/CoreAudio/ALCdevice_coreaudio.cpp
        src/Files/Networking/Sockets/yySocketM.cpp
        src/Files/Debug/Mac/InputQueryM.cpp
        src/Files/Function/Mac/Function_FileM.cpp
        src/Files/Function/Mac/Function_IAPM.cpp
        src/Files/Function/Mac/Function_InteractionM.cpp
        src/Files/Function/Mac/Function_MiscM.cpp
        src/Files/Function/Mac/YoYo_FunctionsM.cpp
        src/Files/Function/Mac/YoYo_GameCenter.mm
    )

    set(MAC_BUNDLE_RESOURCES
        src/Mac_Runner/Resources/icon.icns
        src/Mac_Runner/Resources/splash.png
    )
    set(MAC_BUNDLE_LPROJ_RESOURCES
        src/Mac_Runner/Resources/English.lproj/MainMenu.xib
        src/Mac_Runner/Resources/English.lproj/InfoPlist.strings
    )
    set_source_files_properties(${MAC_BUNDLE_RESOURCES} PROPERTIES
        MACOSX_PACKAGE_LOCATION Resources
    )
    set_source_files_properties(${MAC_BUNDLE_LPROJ_RESOURCES} PROPERTIES
        MACOSX_PACKAGE_LOCATION Resources/English.lproj
    )

    add_executable(Runner MACOSX_BUNDLE
        ${RUNNER_SOURCES}
        ${MAC_BUNDLE_RESOURCES}
        ${MAC_BUNDLE_LPROJ_RESOURCES}
    )
    set_target_properties(Runner PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/src/Mac_Runner/Resources/Info.plist.in"
    )
    target_include_directories(Runner PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Mac_Runner"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Mac_Runner/Mac"
    )
    target_link_libraries(Runner PRIVATE
        yoyo_third_party_libs
        "-framework Cocoa"
        "-framework OpenGL"
        "-framework CoreVideo"
        "-framework CoreAudio"
        "-framework AudioUnit"
        "-framework CoreMIDI"
        "-framework CoreFoundation"
        "-framework CoreServices"
        "-framework CFNetwork"
        "-framework IOKit"
        "-framework Security"
        "-framework SystemConfiguration"
        "-framework WebKit"
        "-Wl,-weak_framework,StoreKit"
        "-Wl,-weak_framework,GameController"
        z
        iconv
        pthread
        dl
        m
    )
    if(YOYO_USE_OPENSSL_RECEIPT)
        target_link_libraries(Runner PRIVATE crypto)
    endif()
else()
    list(APPEND RUNNER_SOURCES
        src/Linux/GameMakerM.cpp
        src/iPad_RomFileData.cpp
        src/Linux/MemoryManagerInitM.cpp
        src/Linux/ProfileM.cpp
        src/Linux/ThreadM.cpp
        src/Linux/mutexM.cpp
        src/Files/Base/Linux/ConsoleM.cpp
        src/Files/Base/Linux/InitFileM.cpp
        src/Files/Base/Linux/UtilsM.cpp
        src/Files/Platform/Linux/TFontM.cpp
        src/Files/Platform/Linux/TFormM.cpp
        src/Files/Runner/Linux/Runner_FormM.cpp
        src/Files/Runner/Linux/Runner_LoadM.cpp
        src/Files/Runner/Linux/Runner_LogoM.cpp
        src/Files/IO/Linux/GamepadM.cpp
        src/Files/IO/Linux/IO_MainM.cpp
        src/Files/IO/Linux/LoadSave.cpp
        src/Files/Font/Linux/Font_ClassM.cpp
        src/Files/Code/Linux/Code_ErrorM.cpp
        src/Files/Run/Linux/Run_Handle_InteractionM.cpp
        src/Files/Run/Linux/Run_ScoreM.cpp
        src/Files/Graphics/Linux/Graphics_WindowM.cpp
        src/Files/Graphics_API/Linux/Graphics_DisplayM.cpp
        src/Files/Graphics_API/Linux/TexturesM.cpp
        src/Files/Graphics_API/CommonOpenGL/GraphicsM.cpp
        src/Files/Graphics_API/CommonOpenGL/GraphicsRecorderM.cpp
        src/Files/Graphics_API/CommonOpenGL/Graphics_DisplayM.cpp
        src/Files/Graphics_API/CommonOpenGL/Graphics_FunctionsM.cpp
        src/Files/Graphics_API/CommonOpenGL/LightM.cpp
        src/Files/Graphics_API/CommonOpenGL/MaterialsM.cpp
        src/Files/Graphics_API/CommonOpenGL/ShaderM.cpp
        src/Files/Graphics_API/CommonOpenGL/ShaderManagerM.cpp
        src/Files/Graphics_API/CommonOpenGL/TexturesM.cpp
        src/Files/Graphics_API/CommonOpenGL/VertexBuilderM.cpp
        src/Files/Graphics_API/CommonOpenGL/Shaders/PixelShaderSource.cpp
        src/Files/Graphics_API/CommonOpenGL/Shaders/VertexShaderSource.cpp
        src/Files/Support/Linux/Support_CDM.cpp
        src/Files/Support/Linux/Support_DLLM.cpp
        src/Files/Support/Linux/Support_FileM.cpp
        src/Files/Support/Linux/Support_VariousM.cpp
        src/Files/DPlay/Linux/DPlay_Main.cpp
        src/Files/Sound/Linux/MP3.cpp
        src/Files/Sound/YYOpenAL/AL/ALCdevice_openal.cpp
        src/Files/Networking/Sockets/yySocketM.cpp
        src/Files/Debug/Linux/DialogBoxM.cpp
        src/Files/Debug/Linux/InputQueryM.cpp
        src/Files/Function/Linux/Function_FileM.cpp
        src/Files/Function/Linux/Function_IAPM.cpp
        src/Files/Function/Linux/Function_InteractionM.cpp
        src/Files/Function/Linux/Function_MiscM.cpp
        src/Files/Function/Linux/YoYo_FunctionsM.cpp
    )

    add_executable(runner ${RUNNER_SOURCES})
    target_include_directories(runner PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    if(YOYO_FORCE_M32)
        target_link_directories(runner PRIVATE "/usr/lib/i386-linux-gnu")
    endif()
    target_link_libraries(runner PRIVATE
        -Wl,--start-group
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
endif()
