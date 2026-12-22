SSX3+ Launcher: the licences of the parts it is made of

SSX3Plus.exe is the SSX3+ launcher (a fan-made PC port's launcher; not made or endorsed by the makers of SSX 3). It
is a .NET program, its files in launcher\bin\, made with these parts:

- the .NET runtime (Microsoft.NETCore.App 11): MIT, dotnet_MIT.txt; its third-party notices,
  dotnet_THIRD-PARTY-NOTICES.txt;
- Avalonia (the window, layout and controls): MIT, Avalonia_MIT.txt; MicroCom.Runtime: MIT, MicroCom_MIT.txt;
- SkiaSharp and HarfBuzzSharp (drawing and text; libSkiaSharp.dll, libHarfBuzzSharp.dll): MIT,
  SkiaSharp_HarfBuzzSharp_MIT.txt; Skia, HarfBuzz and the other projects they include,
  SkiaSharp_HarfBuzzSharp_THIRD-PARTY-NOTICES.txt;
- ANGLE (av_libglesv2.dll, OpenGL ES on Direct3D): BSD, ANGLE_BSD.txt;
- SDL 3 (SDL3.dll, the gamepad): zlib, SDL3_zlib.txt;
- the fonts Audiowide and Saira, inside SSX3Plus.dll: SIL Open Font License 1.1, Audiowide_OFL.txt, Saira_OFL.txt;
- the controllers' button pictures, inside SSX3Plus.dll: from "FREE Input Prompts Pack" by juliocacko, CC0 1.0
  Universal (no rights reserved; thanks to juliocacko).

The game itself is in game\<version>\, with its own licences in game\<version>\licenses\.
