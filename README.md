# auto-artnet

A small Art-Net color controller for an **AIR2DMX** Wi-Fi node driving
RGBAW+UV fixtures such as the **Fun Generation SePar Hex**. It sets a
static color, runs timed fades between two colors and starts saved
fades on a daily schedule, all from a lightweight web UI.

Both builds have the same features, because everything apart from the
sockets, clock and storage lives in one shared library:

| Build     | Runs on                         | Web UI                         |
|-----------|---------------------------------|--------------------------------|
| `esp32c3` | ESP32-C3 board on your Wi-Fi    | `http://auto-artnet.local/`    |
| `windows` | Windows PC (also Linux/macOS)   | `http://127.0.0.1:8080/`       |

The unit tests run in the `windows` environment, so there is no third
build.

## Layout

```
lib/auto-artnet/src/auto_artnet/   shared core, no platform code
  Platform.h        interfaces: IUdpSocket, IClock, ISettingsStore, IHost
  ArtNetProtocol    ArtDmx / ArtPoll encoding, ArtPollReply parsing
  ArtNetLink        sends the universe, polls, tracks node state
  Color, Fixture    RGBAW+UV color -> DMX channels via a layout string
  LightEngine       static color or a running fade
  Scheduler         daily/weekday start times, resume after restarts
  Settings          configuration + JSON (ArduinoJson)
  WebApi, WebUiPage HTTP routes + the embedded single-page UI
  App               ties it all together: begin(), loop(), handleHttp()
src/esp32/          WiFiUDP, SNTP clock, NVS store, WebServer, mDNS
src/windows/        Winsock UDP, mini HTTP server, system clock, file
test/               Unity tests of the shared core with fakes
```

A platform's `main()` only creates its adapters, passes them to `App`,
calls `app.loop()` continuously and forwards HTTP requests to
`app.handleHttp()`.

## Quick start

1. Install VS Code with the PlatformIO IDE extension and open this
   folder.
2. Windows build and tests need a host compiler, see
   [WINDOWS.md](WINDOWS.md).
3. ESP32-C3: copy `include/secrets.example.h` to `include/secrets.h`,
   enter your Wi-Fi, then:

```sh
pio test -e windows                 # unit tests (50 cases)
pio run -e windows                  # desktop program
pio run -e esp32c3 -t upload        # flash the ESP32-C3
pio device monitor -e esp32c3       # serial log shows the IP
```

## Connecting the AIR2DMX

The AIR2DMX accepts Art-Net on universe 0 (Net 0, Sub-Net 0) by
default. It has two modes:

- **Hotspot mode (factory default).** Join its Wi-Fi; the node is
  `2.0.0.1`, and broadcast is `2.255.255.255`. On Windows this works
  directly. An ESP32 can join the hotspot too, but there is no
  internet there, so its clock never syncs and the schedule stays
  paused.
- **Router mode.** The node joins your home Wi-Fi. Use its IP address,
  or the subnet broadcast (for example `192.168.0.255`) as node IP.
  Recommended for the ESP32 and for schedules.

In the web UI, the node card shows **online** once the node answers
ArtPoll. Art-Net has no acknowledgement for DMX data, so "online" means
the node replied within the last 10 s, not that a fixture lit up.
Discovered nodes can be selected with **Use**.

## Fixture layout

Channel order is a string of letters: `R G B A W U` (UV), `D` (dimmer,
always 255) and `-` (unused/strobe open, always 0). Presets:

| Preset                      | Layout     |
|-----------------------------|------------|
| SePar Hex 6-channel mode    | `RGBWAU`   |
| SePar Hex 8-channel mode    | `DRGBWAU-` |
| Generic RGBAW+UV 6-channel  | `RGBAWU`   |

The SePar Hex manual lists white on channel 4 and amber on channel 5,
so the default is `RGBWAU`, not `RGBAWU`. Set **Count** for several
identical fixtures patched one after another.

## Fades and schedule

- A fade has a name, a `from` and `to` color and a duration in seconds
  (0 to 86400). **Run** starts it right away, without saving.
- After a fade ends, its `to` color stays on.
- Schedule entries start a saved fade at `HH:MM` on selected weekdays.
- If the controller boots, or the PC wakes, in the middle of a
  scheduled fade, the fade resumes at the right point. Fades that
  have already ended are not replayed.
- **Save settings** stores everything: NVS flash on the ESP32,
  `auto-artnet.json` on Windows. The ESP32 uses Central European time;
  change `AUTO_ARTNET_TIMEZONE` in `platformio.ini` for other zones.

## HTTP API

| Method | Path            | Body / result                               |
|--------|-----------------|---------------------------------------------|
| GET    | `/api/state`    | node state, discovered nodes, output, clock |
| GET    | `/api/config`   | settings JSON                               |
| PUT    | `/api/config`   | full or partial settings; validated, saved  |
| POST   | `/api/color`    | `{"r":0,"g":0,"b":0,"a":255,"w":128,"uv":0}` |
| POST   | `/api/fade`     | fade object, or `{"index": 0}`              |
| POST   | `/api/discover` | send an ArtPoll now                         |

```powershell
curl.exe -X POST http://127.0.0.1:8080/api/color -d '{\"a\":255,\"w\":100}'
```

## Notes and limits

- One universe and one target node. The ArtDmx data is sent when it
  changes (up to 40 frames/s) and repeated once per second.
- The web UI has no login. The Windows build listens on 127.0.0.1
  unless started with `--http-bind 0.0.0.0`.
- Not yet verified on physical ESP32-C3, AIR2DMX or SePar hardware;
  the tests use fakes and a local mock node.
