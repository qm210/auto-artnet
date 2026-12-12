# auto-artnet on Windows

The Windows program is the full controller: Art-Net output to the
AIR2DMX, node discovery, fades, schedule and the web UI. It is the
same code as the ESP32-C3 firmware with Windows sockets underneath.

## Run the prebuilt executable

Extract `auto-artnet-windows-x64.zip`, open PowerShell in that folder
and start it:

```powershell
.\auto-artnet.exe
```

Then open <http://127.0.0.1:8080/> in a browser. Stop with Ctrl+C.
Settings are saved to `auto-artnet.json` in the current folder.

If Windows Firewall asks, allow **private networks**; otherwise the
ArtPollReplies from the node are blocked and it stays "searching".

Options:

```
--http-port N      web UI port (default 8080)
--http-bind IP     web UI interface (default 127.0.0.1; 0.0.0.0 = LAN)
--bind IP          local interface for Art-Net (default 0.0.0.0)
--broadcast IP     ArtPoll destination (default 255.255.255.255)
--config FILE      settings file (default auto-artnet.json)
```

With several network adapters (Ethernet + Wi-Fi), pick the Wi-Fi one,
for example when connected to the AIR2DMX hotspot:

```powershell
.\auto-artnet.exe --bind 2.0.0.10 --broadcast 2.255.255.255
```

(`ipconfig` shows the address Windows got from the hotspot.)

Only one program can own UDP port 6454. Close other Art-Net software
(for example DMX desk apps) first.

## Build it yourself

1. Install [MSYS2](https://www.msys2.org/). In its **UCRT64** shell:

   ```sh
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc
   ```

2. In VS Code, open a **PlatformIO Core CLI** terminal and put the
   compiler on PATH for this session:

   ```powershell
   $env:Path = "C:\msys64\ucrt64\bin;$env:Path"
   pio test -e windows
   pio run -e windows
   .\dist\auto-artnet.exe
   ```

   Or add `C:\msys64\ucrt64\bin` permanently to your user PATH and
   restart VS Code.

Every `pio run -e windows` (or **Build** for `env:windows` in the
PlatformIO sidebar) copies the linked program to `dist/`
(git-ignored); see `scripts/desktop_build.py`. The original stays in
`.pio/build/windows/`.

The test binary is called `program.exe` and lives next to
`auto-artnet.exe`; running the tests never overwrites the real program.

## End-to-end check without hardware

```powershell
python scripts\test_desktop.py .pio\build\windows\auto-artnet.exe
```

This starts the program, fakes an AIR2DMX on `127.0.0.2`, drives the
web API and checks the DMX bytes the mock node receives.
