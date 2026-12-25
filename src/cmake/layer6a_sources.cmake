# Layer 6A: Engine Subsystems (Support, Sound, Physics, Networking, Debug, Steam, IAP, Motion, Extension, DPlay, Trigger, Action)
set(YOYO_LAYER6A_SOURCES
    # Files/Support
    src/Files/Support/Support_Color.cpp
    src/Files/Support/Support_DLL.cpp
    src/Files/Support/Support_Data_Structures.cpp
    src/Files/Support/Support_MD5.cpp
    src/Files/Support/Support_SHA1.cpp
    src/Files/Support/Support_Stream.cpp
    src/Files/Support/Support_Timing.cpp
    src/Files/Support/Support_Various.cpp

    # Files/Motion, Files/Extension, Files/Trigger, Files/Action
    src/Files/Motion/Motion_Grid.cpp
    src/Files/Motion/Motion_Potential.cpp
    src/Files/Extension/Extension_Class.cpp
    src/Files/Extension/Extension_Main.cpp
    src/Files/Trigger/Trigger_Class.cpp
    src/Files/Trigger/Trigger_Main.cpp
    src/Files/Action/Action_Class.cpp

    # Files/Sound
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

    # Files/Physics
    src/Files/Physics/PhysicsContactListener.cpp
    src/Files/Physics/PhysicsContactStack.cpp
    src/Files/Physics/PhysicsFixture_Class.cpp
    src/Files/Physics/PhysicsJoint_Class.cpp
    src/Files/Physics/PhysicsObject_Class.cpp
    src/Files/Physics/PhysicsWorldDebugRender.cpp
    src/Files/Physics/PhysicsWorld_Class.cpp

    # Files/Networking
    src/Files/Networking/Networking_Manager.cpp
    src/Files/Networking/yyServer.cpp
    src/Files/Networking/yySocket.cpp

    # Files/Debug
    src/Files/Debug/Debug_GameData.cpp
    src/Files/Debug/Debug_NetworkInterface.cpp
    src/Files/Debug/InputQuery.cpp
    src/Files/Debug/Profiler.cpp

    # Files/Steam
    src/Files/Steam/steam_apps.cpp
    src/Files/Steam/steam_friends.cpp
    src/Files/Steam/steam_funcs.cpp
    src/Files/Steam/steam_init.cpp
    src/Files/Steam/steam_remotestorage.cpp
    src/Files/Steam/steam_screenshots.cpp
    src/Files/Steam/steam_ugc.cpp
    src/Files/Steam/steam_user.cpp
    src/Files/Steam/steam_userstats.cpp

    # Files/IAP
    src/Files/IAP/IAPProduct_Class.cpp
    src/Files/IAP/IAPPurchase_Class.cpp
)

if(WIN32)
    list(APPEND YOYO_LAYER6A_SOURCES
        src/Files/Support/Win32/Support_CDM.cpp
        src/Files/Support/Win32/Support_DLLM.cpp
        src/Files/Support/Win32/Support_FileM.cpp
        src/Files/Support/Win32/Support_VariousM.cpp
        src/Files/Sound/Win32/MP3.cpp
        src/Files/Networking/Winsock/yySocketM.cpp
        src/Files/Debug/Win32/InputQueryM.cpp
    )
else()
    list(APPEND YOYO_LAYER6A_SOURCES
        src/Files/Support/Linux/Support_CDM.cpp
        src/Files/Support/Linux/Support_DLLM.cpp
        src/Files/Support/Linux/Support_FileM.cpp
        src/Files/Support/Linux/Support_VariousM.cpp
        src/Files/DPlay/Linux/DPlay_Main.cpp
        src/Files/Sound/Linux/MP3.cpp
        src/Files/Networking/Sockets/yySocketM.cpp
        src/Files/Debug/Linux/DialogBoxM.cpp
        src/Files/Debug/Linux/InputQueryM.cpp
    )
endif()
