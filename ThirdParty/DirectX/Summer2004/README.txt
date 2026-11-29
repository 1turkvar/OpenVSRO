DirectX 9.0 SDK Update (Summer 2004) headers
============================================

Release   Microsoft DirectX 9.0 SDK Update (Summer 2004), DirectX 9.0c: D3D_SDK_VERSION 32,
          D3D9b_SDK_VERSION 31, D3DX_SDK_VERSION 22, DIRECT3D_VERSION / DIRECTSOUND_VERSION 0x0900.
Source    dxsdk_sum2004.exe (239008008 bytes, SHA-256
          96cf9a2ee49ac42cca5c296a027c56a0928803ff16c693d3a9c5f95826a22402), the Microsoft package
          (original URL download.microsoft.com/download/7/e/9/7e9f48c6-f28a-469b-9b8e-cc84032efbd4/
          dxsdk_sum2004.exe, no longer served) as already extracted on the build machine with 7-Zip
          (no installer run). Copied unchanged from its Include folder (Include\, CRLF kept: the
          repository's .gitattributes marks this folder -text).
License   DirectX SDK EULA.txt and "directx redist.txt" of the same package (Documentation\License
          Agreements), copied next to this file. The headers are Microsoft code under that EULA.

Files     d3d9.h d3d9types.h d3d9caps.h, d3dx9.h d3dx9anim.h d3dx9core.h d3dx9effect.h d3dx9math.h
          d3dx9math.inl d3dx9mesh.h d3dx9shader.h d3dx9shape.h d3dx9tex.h d3dx9xof.h, ddraw.h
          dsound.h. No libraries: client_lib is a static library; the exe link adds them later.
Used by   the client build only (Makefile CL_DEFS /IThirdParty\DirectX\Summer2004\Include); the
          servers do not include DirectX.

Release of the original client
------------------------------
sro_client.exe imports d3d9.dll (Direct3DCreate9), DDRAW.dll (DirectDrawCreateEx) and DSOUND.dll
(ordinal 11, DirectSoundCreate8); it has no d3dx9_xx.dll import: D3DX is the static d3dx9.lib of a
pre-DLL SDK (D3DX code and strings in .text / .rdata: "D3DX9 Shader Compiler", "D3DX9 Shader
Assembler", the D3DX registry values "DisableD3DXPSGP" / "D3DXDoNotMute", the shader profile table
vs_1_0..vs_3_sw / ps_1_0..ps_3_sw / tx_1_0, "asm_fragment"). All three Direct3DCreate9 calls
(0xB8DA68, 0xBAE3FE, 0xBB1E35) push 0x1F = 31: the D3D_SDK_VERSION of the DirectX 9.0 / 9.0a / 9.0b
headers (the 9.0c headers define it as 32 and keep 31 as D3D9b_SDK_VERSION). The D3D sample framework
in the client (CD3DApplication, D3DEnumeration with CArrayList, "Software\Microsoft\DirectX SDK") is
the pre-DXUT one of the same SDKs. The profile table has no ps_2_a / vs_2_a and the compiler banner
carries no version number, which points to the early DirectX 9.0 headers rather than 9.0b; the binary
does not show more.
No DirectX 9.0 / 9.0a / 9.0b SDK is available from Microsoft any more. Summer 2004 is the oldest
DirectX 9 SDK available here; its d3d9 / ddraw / dsound interfaces, vtable slot order and the
D3DCAPS9 / D3DPRESENT_PARAMETERS layouts used by the client are the same. Code that calls
Direct3DCreate9 passes D3D9b_SDK_VERSION (31), the value the original's headers called D3D_SDK_VERSION.
