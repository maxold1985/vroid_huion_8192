# vroid_huion_8192 — HuionInkBridge

Experimental C++17/Win32 bridge between WinTab, Windows Ink and VRoid Studio.

## Status

**Research prototype (v1.00 RC). Not validated on Windows with Huion Kamvas 13 or VRoid Studio.** The IL2CPP hooks use version-specific offsets and are experimental. Do not assume compatibility with other versions. Original VRoid binaries are not included or modified.

## Build

Requires Windows x64, CMake, MSVC, Git and network access to fetch MinHook v1.3.4.

```powershell
.\build-test.ps1
.\build\Release\BridgeGUI.exe
```

## Contents

- Native Win32 GUI and pressure diagnostics
- WinTab capture, raw pressure and sample ring
- Experimental Unity/IL2CPP hooks and loader
- InkRelay synthetic pointer experiment
- C++17 unit tests and GitHub Actions workflow

## Safety

Use for testing only. Verify the exact target binary version before attempting hooks. Keep backups and do not include proprietary GameAssembly.dll, UnityPlayer.dll or global-metadata.dat in this repository.

See `README.txt` for detailed technical notes.
