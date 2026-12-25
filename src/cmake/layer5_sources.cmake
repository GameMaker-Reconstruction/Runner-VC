# Layer 5: Graphics, OpenGL Backend, Shaders, Vertex, Particles & Spine Animation (39 translation units)
set(YOYO_LAYER5_SOURCES
    # Files/Graphics_API (OpenGL Backend, PNG/JPEG, Perf, Recorder, Shaders)
    src/Files/Graphics_API/GraphicsRecorder.cpp
    src/Files/Graphics_API/Graphics_Perf.cpp
    src/Files/Graphics_API/JPEG_Main.cpp
    src/Files/Graphics_API/PNG_Main.cpp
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

    # Files/Graphics (2D/3D Drawing, PrimBuilder, Camera, Surface, Text, Texture, Window, Bitmap32, D3D)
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
    src/Files/Graphics/Linux/Graphics_WindowM.cpp
    src/Files/Graphics/PrimBuilder.cpp

    # Files/Shader & Files/Vertex
    src/Files/Shader/Shader_Class.cpp
    src/Files/Shader/Shader_Main.cpp
    src/Files/Vertex/Vertex_Class.cpp
    src/Files/Vertex/Vertex_Manager.cpp

    # Files/Particle & Files/Animation (Spine)
    src/Files/Particle/Particle_Effect.cpp
    src/Files/Particle/Particle_Main.cpp
    src/Files/Animation/SkeletonAnimation_Class.cpp
)
