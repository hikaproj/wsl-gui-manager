# Third-Party Notices

WSL GUI Manager is Copyright (c) 2026 Hikaproj and licensed under the MIT License (see LICENSE).
The application itself does not include third-party source code written by others in `src/`; the distributed
binary statically links the following toolchain runtimes and references Microsoft documentation as noted below.

## LLVM libc++ / libc++abi / libunwind
The Windows executable is statically linked with the C++ standard library from LLVM.
- libc++ and libc++abi: Apache License v2.0 with LLVM Exceptions
- libunwind: MIT License
- Project: https://llvm.org/ and https://github.com/llvm/llvm-project

## mingw-w64 runtime and headers
Compiled with an LLVM-MinGW toolchain that provides the mingw-w64 headers and runtime.
- mingw-w64 is distributed under the Zope Public License 2.1 and compatible permissive licenses.
- Project: https://www.mingw-w64.org/ and https://github.com/mstorsjo/llvm-mingw

## NSIS (installer only)
The setup executable `WSL-GUI-Manager-Setup-1.0.0.exe` is created with the Nullsoft Scriptable Install System.
- NSIS license: zlib/libpng license with the original author notice.
- Project: https://nsis.sourceforge.io/

## Microsoft Learn documentation
Command and configuration coverage was derived from the public WSL documentation at
https://learn.microsoft.com/ja-jp/windows/wsl/ (Microsoft Learn content is licensed under CC BY 4.0).
No Microsoft source code is included; `wsl.exe` and WSL are components of Windows provided by Microsoft.

## Icons and artwork
`assets/app-icon.svg`, `assets/app.ico`, `assets/tray-running.ico` and `assets/tray-stopped.ico` are original
works created for this project by Hikaproj.

## Build and test tools (not distributed)
- CMake (BSD-3-Clause), Zig (MIT) for native test builds, Python with Pillow and NumPy for icon rendering.
