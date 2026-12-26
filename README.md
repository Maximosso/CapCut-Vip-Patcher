# CapCut VIP Patcher

A standalone Windows launcher that unlocks Pro features in CapCut Desktop while
CapCut is running. It finds your CapCut installation automatically, opens
CapCut if needed, and applies the unlock in memory. Nothing in your CapCut
installation is changed on disk.

## Download

Get the latest `CapCutVIP.exe` from the
[Releases](https://github.com/Maximosso/CapCut-Vip-Patcher/releases/latest) page.

## Requirements

- Windows 10 or 11 (64-bit)
- CapCut Desktop installed and launched at least once
- No other software or dependencies

## How to use

1. Double-click `CapCutVIP.exe`.
2. Wait for the message **CapCut is ready with VIP features**. If CapCut is
   not running, the launcher starts it for you.
3. Press Enter to close the launcher. Leave CapCut open and use it normally.

If you run the launcher while an already-patched CapCut is open, it is safe:
it detects that everything is already applied and changes nothing.

## Good to know

- The unlock lasts only for the current CapCut session. If you close CapCut
  completely, run `CapCutVIP.exe` again before using it.
- To return to normal behavior, simply close and reopen CapCut without running
  the launcher.
- No CapCut files are modified, so updates and normal repairs keep working.

## Troubleshooting

- **CapCut installation not found**: open CapCut once from the Start menu or
  desktop, close it, then run `CapCutVIP.exe` again.
- **Timed out waiting for CapCut**: start CapCut manually, wait until the home
  screen appears, then run `CapCutVIP.exe`.
- **Windows warns about the app**: choose to run it anyway. The launcher needs
  permission to attach to the running CapCut process, which security software
  can flag for this kind of tool.

## Build from source

You need a C++20 compiler with the Windows headers. The project has no
third-party dependencies. With MinGW-w64 (for example MSYS2 UCRT64), run this
from the repository root:

```powershell
g++ -std=c++20 -O2 -Iincludes main.cpp `
  src/patcher/Signature.cpp src/patcher/PatchCatalog.cpp `
  src/patcher/RemoteProcess.cpp src/patcher/CapCutLocator.cpp `
  src/patcher/Patcher.cpp src/launcher/Tui.cpp `
  src/launcher/Launcher.cpp -o CapCutVIP.exe `
  -static -static-libgcc -static-libstdc++
```

The build produces `CapCutVIP.exe` in the repository root. The `-static` flag
links the MinGW runtime statically, so no extra runtime DLLs are needed.
