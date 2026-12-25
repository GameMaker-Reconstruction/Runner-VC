# Layer 4: GML Bytecode VM, Main Loop, Interaction, Score, and Entry Points (22 translation units)
set(YOYO_LAYER4_SOURCES
    # Files/Code (GML Bytecode VM & Runtime)
    src/Files/Code/Code_Constant.cpp
    src/Files/Code/Code_Error.cpp
    src/Files/Code/Code_Function.cpp
    src/Files/Code/Code_Main.cpp
    src/Files/Code/Code_Variable.cpp
    src/Files/Code/Linux/Code_ErrorM.cpp
    src/Files/Code/VMBuffer.cpp
    src/Files/Code/VM_Disasm.cpp
    src/Files/Code/VM_Exec.cpp

    # Files/Run (Main Loop, Collision, Commands, Interaction, Score)
    src/Files/Run/Run_Command.cpp
    src/Files/Run/Run_Global.cpp
    src/Files/Run/Run_Handle_Collision.cpp
    src/Files/Run/Run_Handle_Interaction.cpp
    src/Files/Run/Run_Handle_Others.cpp
    src/Files/Run/Run_LoadSave.cpp
    src/Files/Run/Run_Main.cpp
    src/Files/Run/Run_Score.cpp
    src/Files/Run/Linux/Run_Handle_InteractionM.cpp
    src/Files/Run/Linux/Run_ScoreM.cpp

    # Top-level Runner entry points & embedded ROM disk
    src/GameMaker.cpp
    src/Linux/GameMakerM.cpp
    src/iPad_RomFileData.cpp
)
