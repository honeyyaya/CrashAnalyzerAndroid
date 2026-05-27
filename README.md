# CrashAnalyzerAndroid

`CrashAnalyzerAndroid` is a Windows desktop tool for analyzing Android native
crash dumps.

Frontend:

- Qt 6 QML

Backend:

- C++

Main workflow:

1. Select a `.dmp` file
2. Select an `.apk`, a single `.so`, or a folder containing `.so` files
3. Generate `.sym` files with `dump_syms.exe`
4. Run `minidump_stackwalk.exe`
5. Display the full crash report in the UI
6. Highlight missing symbol modules and likely crash frames

## Features

- Automatic APK extraction for `lib/*.so`
- Automatic symbol generation and symbol cache output
- Full `report.txt` display in the main view
- Missing module summary
- Report export
- Windows installer packaging through Inno Setup

## Project Structure

```text
.
├─ assets/                 app icon assets
├─ external-tools/         runtime analysis tools and legacy batch scripts
│  └─ legacy-scripts/      old manual workflow scripts
├─ installer/              Inno Setup script
├─ qml/                    QML frontend
├─ resources/              Qt resource files
├─ scripts/                build and packaging scripts
├─ src/                    C++ backend
├─ CMakeLists.txt
├─ README.md
└─ .gitignore
```

## Requirements

- Windows
- Qt `6.8.3`
- MinGW kit for Qt `6.8.3`
- CMake `3.21+`
- Ninja
- PowerShell
- Inno Setup 6

Default local environment used by this project:

- `D:\Qt\6.8.3\mingw_64`
- `D:\Qt\Tools\mingw1310_64\bin`
- `D:\Qt\Tools\Ninja\ninja.exe`

## Build

Example:

```powershell
set PATH=D:\Qt\Tools\mingw1310_64\bin;D:\Qt\Tools\Ninja;%PATH%
cmake -S . -B build-stage -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH=D:/Qt/6.8.3/mingw_64 `
  -DCMAKE_MAKE_PROGRAM=D:/Qt/Tools/Ninja/ninja.exe `
  -DCMAKE_CXX_COMPILER=D:/Qt/Tools/mingw1310_64/bin/g++.exe
cmake --build build-stage
```

## External Tools

`external-tools/` is part of the repository and is required at runtime.

Included:

- `dump_syms.exe`
- `minidump_stackwalk.exe`
- dependent DLLs for `minidump_stackwalk.exe`
- upstream license files
- legacy batch scripts for the old manual process

The application and packaging scripts look in `external-tools/` first.

## Packaging

### 1. Build the stage directory

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\stage_for_inno.ps1
```

This produces:

- `dist\stage\CrashAnalyzerAndroid`

### 2. Build the installer

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build_inno_installer.ps1
```

Or compile manually with Inno Setup using:

- `installer\CrashAnalyzerAndroid.iss`

Installer output:

- `dist\installer`

## Notes

- Build outputs and packaged outputs are ignored by `.gitignore`.
- `external-tools/` should be committed.
- `dist/`, `build-stage/`, `build-release/`, and runtime-generated reports
  should not be committed.
