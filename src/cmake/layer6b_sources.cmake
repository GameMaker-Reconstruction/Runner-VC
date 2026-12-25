# Layer 6B: GML Standard Library Functions
set(YOYO_LAYER6B_SOURCES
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
)

if(WIN32)
    list(APPEND YOYO_LAYER6B_SOURCES
        src/Files/Function/Win32/Function_FileM.cpp
        src/Files/Function/Win32/Function_IAPM.cpp
        src/Files/Function/Win32/Function_InteractionM.cpp
        src/Files/Function/Win32/Function_MiscM.cpp
        src/Files/Function/Win32/YoYo_FunctionsM.cpp
    )
else()
    list(APPEND YOYO_LAYER6B_SOURCES
        src/Files/Function/Linux/Function_FileM.cpp
        src/Files/Function/Linux/Function_IAPM.cpp
        src/Files/Function/Linux/Function_InteractionM.cpp
        src/Files/Function/Linux/Function_MiscM.cpp
        src/Files/Function/Linux/YoYo_FunctionsM.cpp
    )
endif()
