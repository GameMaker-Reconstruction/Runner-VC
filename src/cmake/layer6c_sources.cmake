# Layer 6C: Embedded Javascript Runtime + SoundHardware & YYOpenAL Custom Mixer
set(YOYO_LAYER6C_SOURCES
    # Files/Javascript (unity-build wrapper #including all 20 Javascript_*/dtoa/utf8proc subfiles)
    src/Files/Javascript/Javascript.cpp

    # Files/Sound/OpenAL hardware facade
    src/Files/Sound/OpenAL/SoundHardware.cpp

    # Files/Sound/YYOpenAL custom YoYo OpenAL software mixer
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
)

if(WIN32)
    list(APPEND YOYO_LAYER6C_SOURCES
        src/Files/Sound/YYOpenAL/Win32/ALCdevice_dsound.cpp
    )
else()
    list(APPEND YOYO_LAYER6C_SOURCES
        src/Files/Sound/YYOpenAL/AL/ALCdevice_openal.cpp
    )
endif()
