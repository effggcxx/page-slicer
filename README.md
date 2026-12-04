# Page Slicer

A small native Windows 10 application for extracting a contiguous range of pages from a PDF.

## Features

- Native Win32 interface (no Electron, browser runtime, Java, Python, or Rust).
- Select a local PDF and choose an inclusive page range (for example, 2–80).
- Writes a new PDF while preserving the original page content; pages are not rasterized.
- All processing happens locally on your PC.
- Built with C++20 and [QPDF](https://github.com/qpdf/qpdf).

## Download

The Windows x64 executable is built by GitHub Actions. Open the repository's **Actions** tab, select the latest **Build Page Slicer** run, and download the `PageSlicer-Windows-x64` artifact.

## Build locally

Requirements: Visual Studio 2022 C++ tools, CMake 3.20+, and vcpkg (set `VCPKG_INSTALLATION_ROOT` to its folder). The configure step installs QPDF automatically.

```powershell
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_INSTALLATION_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static
cmake --build build --config Release
```

The executable is written to `build/Release/PageSlicer.exe`.

## Notes

- Page numbers start at 1.
- The selected range includes both the first and last page.
- The original PDF is never modified.
