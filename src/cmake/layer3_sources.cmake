# Layer 3: WAD/IFF Loading, I/O, Buffers, and Core Asset Classes
set(YOYO_LAYER3_SOURCES
    # Files/Runner, Files/Option, Files/Language
    src/Files/Runner/Runner_Form.cpp
    src/Files/Runner/Runner_Splash.cpp
    src/Files/Option/Option_Main.cpp
    src/Files/Language/Language_Manager.cpp

    # Files/IO
    src/Files/IO/Gamepad_Class.cpp
    src/Files/IO/IO_Main.cpp
    src/Files/IO/LoadSaveFOpen.cpp

    # Files/Buffer
    src/Files/Buffer/Buffer_Fast.cpp
    src/Files/Buffer/Buffer_Manager.cpp
    src/Files/Buffer/Buffer_Network.cpp
    src/Files/Buffer/Buffer_Standard.cpp
    src/Files/Buffer/Buffer_Vertex.cpp
    src/Files/Buffer/IBuffer.cpp

    # Files/Script, Files/TimeLine, Files/Path, Files/Background, Files/Font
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

    # Files/Sprite
    src/Files/Sprite/Sprite_Class.cpp
    src/Files/Sprite/Sprite_Main.cpp

    # Files/Room
    src/Files/Room/Room_Class.cpp
    src/Files/Room/Room_Draw.cpp
    src/Files/Room/Room_Layers.cpp
    src/Files/Room/Room_Main.cpp
)

if(WIN32)
    list(APPEND YOYO_LAYER3_SOURCES
        src/Files/Runner/Win32/Runner_FormM.cpp
        src/Files/IO/Win32/DirectInput.cpp
        src/Files/IO/Win32/GamepadM.cpp
        src/Files/IO/Win32/IO_MainM.cpp
        src/Files/IO/Win32/LoadSave.cpp
        src/Files/Font/Win32/Font_ClassM.cpp
    )
else()
    list(APPEND YOYO_LAYER3_SOURCES
        src/Files/Runner/Linux/Runner_FormM.cpp
        src/Files/Runner/Linux/Runner_LoadM.cpp
        src/Files/Runner/Linux/Runner_LogoM.cpp
        src/Files/IO/Linux/GamepadM.cpp
        src/Files/IO/Linux/IO_MainM.cpp
        src/Files/IO/Linux/LoadSave.cpp
        src/Files/Font/Linux/Font_ClassM.cpp
    )
endif()
