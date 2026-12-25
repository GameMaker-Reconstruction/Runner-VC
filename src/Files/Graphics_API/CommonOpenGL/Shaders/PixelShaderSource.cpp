// ============================================================================
// Files/Graphics_API/CommonOpenGL/Shaders/PixelShaderSource.cpp
// Built-in GLSL shader source strings for fixed-function emulation.
// ============================================================================

// PS_Preamble_GLES (80 bytes including NUL terminator)
char PS_Preamble_GLES[] =
    "precision mediump float;\t\t\t\t\t\t\n"
    "#define LOWPREC lowp                           \n";

// PS_Preamble_GL (31 bytes including NUL terminator)
char PS_Preamble_GL[] =
    "#version 120\n"
    "#define LOWPREC \n";

// PS_Common (834 bytes including NUL terminator)
char PS_Common[] =
    "uniform sampler2D gm_BaseTexture;              \n"
    "\n"
    "uniform bool gm_PS_FogEnabled;\t\t\t\t\t\n"
    "uniform LOWPREC vec4 gm_FogColour;             \n"
    "uniform bool gm_AlphaTestEnabled;\t\t\t\t\n"
    "uniform LOWPREC float gm_AlphaRefValue;\t\t\n"
    "\n"
    "void DoAlphaTest(LOWPREC vec4 SrcColour)\t\t\n"
    "{\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "#ifdef USE_ALPHATEST\t\t\t\t\t\t\t\n"
    "\t{\t\t\t\t\t\t\t\t\t\t\t\n"
    "\t\tif (SrcColour.a <= gm_AlphaRefValue)\t\n"
    "\t\t{\t\t\t\t\t\t\t\t\t\t\n"
    "\t\t\tdiscard;\t\t\t\t\t\t\t\n"
    "\t\t}\t\t\t\t\t\t\t\t\t\t\n"
    "\t}\t\t\t\t\t\t\t\t\t\t\t\n"
    "#endif // USE_ALPHATEST\t\t\t\t\t\t\n"
    "}\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "\n"
    "LOWPREC vec4 DoFog(LOWPREC vec4 SrcColour, float fogval) \n"
    "{\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "\tvec4 retCol;\t\t\t\t\t\t\t\t\n"
    "#ifdef USE_FOG\t\t\t\t\t\t\t\t\t\n"
    "\t{\t\t\t\t\t\t\t\t\t\t\t\n"
    "\t\tretCol.rgb = mix(SrcColour.rgb, gm_FogColour.rgb, clamp(fogval, 0.0, 1.0)); \n"
    "\t\tretCol.a = SrcColour.a;\t\t\t\t\t\n"
    "\t}\t\t\t\t\t\t\t\t\t\t\t\n"
    "#else\t// USE_FOG\t\t\t\t\t\t\t\t\n"
    "\tretCol = SrcColour;\t\t\t\t\t\t\t\n"
    "#endif\t// USE_FOG\t\t\t\t\t\t\t\t\n"
    "\treturn retCol;\t\t\t\t\t\t\t\t\n"
    "}\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "\n";

// SV_PixelShader (489 bytes including NUL terminator)
char SV_PixelShader[] =
    "varying vec2 v_vTexcoord;\t\t\t\t\t\t\t\t\t\t\n"
    "varying LOWPREC vec4 v_vColour;\t\t\t\t\t\t\t\t\t\t\n"
    "varying float v_fFog;\t\t\t\t\t\t\t\t\t\t\t\n"
    "\n"
    "void main()\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "{\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "\tLOWPREC vec4 vertColour = v_vColour;\t\t\t\t\t\t\t\t\n"
    "\tLOWPREC vec4 texelColour = texture2D( gm_BaseTexture, v_vTexcoord );\t\n"
    "\tLOWPREC vec4 combinedColour = vertColour * texelColour;\t\t\t\t\n"
    "\n"
    "\tDoAlphaTest(combinedColour);\t\t\t\t\t\t\t\t\n"
    "\tcombinedColour = DoFog(combinedColour, v_fFog);\t\t\t\t\t\t\t\t\n"
    "\n"
    "\tgl_FragColor = combinedColour;\t\t\t\t\t\t\t\t\n"
    "}\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n";

// SVN_PixelShader (489 bytes including NUL terminator)
char SVN_PixelShader[] =
    "varying vec2 v_vTexcoord;\t\t\t\t\t\t\t\t\t\t\n"
    "varying LOWPREC vec4 v_vColour;\t\t\t\t\t\t\t\t\t\t\n"
    "varying float v_fFog;\t\t\t\t\t\t\t\t\t\t\t\n"
    "\n"
    "void main()\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "{\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "\tLOWPREC vec4 vertColour = v_vColour;\t\t\t\t\t\t\t\t\n"
    "\tLOWPREC vec4 texelColour = texture2D( gm_BaseTexture, v_vTexcoord );\t\n"
    "\tLOWPREC vec4 combinedColour = vertColour * texelColour;\t\t\t\t\n"
    "\n"
    "\tDoAlphaTest(combinedColour);\t\t\t\t\t\t\t\t\n"
    "\tcombinedColour = DoFog(combinedColour, v_fFog);\t\t\t\t\t\t\t\t\n"
    "\n"
    "\tgl_FragColor = combinedColour;\t\t\t\t\t\t\t\t\n"
    "}\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n";

// SVN_Lit_PixelShader (489 bytes including NUL terminator)
char SVN_Lit_PixelShader[] =
    "varying vec2 v_vTexcoord;\t\t\t\t\t\t\t\t\t\t\n"
    "varying LOWPREC vec4 v_vColour;\t\t\t\t\t\t\t\t\t\t\n"
    "varying float v_fFog;\t\t\t\t\t\t\t\t\t\t\t\n"
    "\n"
    "void main()\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "{\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "\tLOWPREC vec4 vertColour = v_vColour;\t\t\t\t\t\t\t\t\n"
    "\tLOWPREC vec4 texelColour = texture2D( gm_BaseTexture, v_vTexcoord );\t\n"
    "\tLOWPREC vec4 combinedColour = vertColour * texelColour;\t\t\t\t\n"
    "\n"
    "\tDoAlphaTest(combinedColour);\t\t\t\t\t\t\t\t\n"
    "\tcombinedColour = DoFog(combinedColour, v_fFog);\t\t\t\t\t\t\t\t\n"
    "\n"
    "\tgl_FragColor = combinedColour;\t\t\t\t\t\t\t\t\n"
    "}\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n";

// SVS_PixelShader (324 bytes including NUL terminator)
char SVS_PixelShader[] =
    "varying LOWPREC vec4 v_vColour;\t\t\t\t\t\t\t\t\t\t\n"
    "varying float v_fFog;\t\t\t\t\t\t\t\t\t\t\t\n"
    "\n"
    "void main()\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "{\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "\tLOWPREC vec4 combinedColour = v_vColour;\t\t\t\t\t\t\t\n"
    "\n"
    "\tDoAlphaTest(combinedColour);\t\t\t\t\t\t\t\t\n"
    "\tcombinedColour = DoFog(combinedColour, v_fFog);\t\t\t\t\t\t\t\t\n"
    "\n"
    "\tgl_FragColor = combinedColour;\t\t\t\t\t\t\t\t\n"
    "}\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n";
