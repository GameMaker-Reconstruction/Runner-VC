# Layer 1: Foundation sources (Platform, Linux OS primitives, Files/Base, Files/LLVM, Files/Platform)
set(YOYO_LAYER1_SOURCES
    # Platform
    src/Platform/CRC.cpp
    src/Platform/Matrix.cpp
    src/Platform/MemoryManager.cpp
    src/Platform/RingBuffer.cpp
    src/Platform/SMemoryArray.cpp
    src/Platform/Vector3.cpp

    # Linux OS primitives (ThreadM.cpp includes Platform/Thread_pthread.cpp)
    src/Linux/MemoryManagerInitM.cpp
    src/Linux/ProfileM.cpp
    src/Linux/ThreadM.cpp
    src/Linux/mutexM.cpp

    # Files/Base
    src/Files/Base/Common.cpp
    src/Files/Base/IniFile.cpp
    src/Files/Base/Utils.cpp
    src/Files/Base/VCL.cpp
    src/Files/Base/Linux/ConsoleM.cpp
    src/Files/Base/Linux/InitFileM.cpp
    src/Files/Base/Linux/UtilsM.cpp

    # Files/LLVM
    src/Files/LLVM/LLVM.cpp
    src/Files/LLVM/Ref.cpp

    # Files/Platform
    src/Files/Platform/RomDisk.cpp
    src/Files/Platform/TBitmap.cpp
    src/Files/Platform/TFont.cpp
    src/Files/Platform/Linux/TFontM.cpp
    src/Files/Platform/Linux/TFormM.cpp
)
