# AB Firmware Rollback System

## Context

When flashing new firmware to the ESP32-C3, a broken build leaves the device bricked — no Wi-Fi, no web UI, no way to recover without pulling the device down and flashing via USB. The current flash layout has a **single app partition** (1280 KB at 0x10000), so there's no fallback option.

**Goal**: A dual-bank A/B firmware system with automatic rollback on boot failures, plus a manual rollback button in the web UI.

## Approach

### Partition Layout

Create `partitions.csv` with the following layout for ESP32-C3 (4 MB flash):

```
nvs,data,nvs,0x9000,20K,
otadata,ota,0x10000,8K,
app0,app,,0x108000,1200K,
app1,app,,0x15D000,1200K,
nvs2,data,nvs2,0x2B2000,20K,
spiffs,data,spiffs,0x2BA000,1340K,
```

| Partition | Offset | Size | Purpose |
|-----------|--------|------|---------|
| `nvs` | 0x9000 | 20 KB | Settings storage (shared across slots) |
| `otadata` | 0x10000 | 8 KB | OTA state data |
| `app0` | 0x108000 | 1200 KB | Primary firmware slot |
| `app1` | 0x15D000 | 1200 KB | Secondary firmware slot |
| `nvs2` | 0x2B2000 | 20 KB | Backup NVS (used during swap) |
| `spiffs` | 0x2BA000 | 1340 KB | Filesystem (existing) |

- Each slot gets **1200 KB** (~1.17 MB), enough for the current ~909 KB firmware
- NVS is shared between both slots (user settings persist across rollbacks)
- Total: ~4.0 MB used (fits in 4 MB chip)

### Boot State Tracking

A new `BootStateStore` class writes to NVS under key `"boot-state"`:

```cpp
struct BootState {
    uint8_t active_slot;    // Slot currently running (0 or 1)
    uint8_t upload_slot;    // Slot that receives next firmware upload
    uint16_t boot_counter;  // 0 = healthy, increments on each boot
    uint8_t _pad;
};
```

| Field | Size | Description |
|-------|------|-------------|
| `active_slot` | uint8_t | Slot currently running (0 or 1) |
| `upload_slot` | uint8_t | Slot that receives the next firmware upload |
| `boot_counter` | uint16_t | Increments each boot, resets after successful Wi-Fi connect |

### Boot Logic (`src/esp32/main.cpp`)

```
BOOT START
    │
    ▼
Read BootState from NVS
    │
    ├── Missing/corrupt? → active_slot=0, upload_slot=1, boot_counter=0
    │
    ▼
Increment boot_counter
    │
    ▼
boot_counter > 5?
    │
    ├── YES → auto-switch active_slot to other slot, reset counter, reboot
    │
    ▼
Save BootState to NVS
    │
    ▼
app.begin()
    │
    ▼
Wi-Fi connects successfully?
    │
    ├── YES → reset boot_counter=0, save
    │
    ▼
READY (Web UI running)
```

### Upload Behavior

PlatformIO always flashes to the partition table's default (app0). We override this:

1. **`pio run -e esp32c3 -t upload`** → uses a custom script to flash to `upload_slot`
2. **User controls which slot is "active"** via the web UI
3. **User controls which slot gets the next upload** via the web UI

This enables the staging workflow:

```
Step 1: Boot with active=0 (stable version)
Step 2: Flash new version → goes to upload_slot=1 (staging slot)
Step 3: Test the new version by clicking "Switch Slot" → boots slot 1
Step 4a: If broken → click "Switch Slot" → back to slot 0
        → Fix the bug, flash → still goes to slot 1
Step 4b: If good → either:
         • Keep active=1 (user just chose the running slot)
         • Or click "Swap Active/Upload" → promotes staging to stable,
           next upload goes to the other slot
```

### Web UI Extension

Add a **"System" tab** to the web UI with:
- **Running**: `app0` (which slot is currently executing)
- **Next upload**: `app1` (which slot receives `pio run -t upload`)
- **Boot counter**: `0` (healthy) or `N` (consecutive boot failures)
- **"Switch Slot" button** → changes `active_slot`, reboots to the other slot
- **"Swap Active/Upload" button** → swaps which slot is active and which receives uploads
- **"Factory Reset" button** → clears NVS, resets to defaults

### Files to Modify

| File | Change |
|------|--------|
| `partitions.csv` | **New file** — dual-bank partition table |
| `platformio.ini` | Reference the partition table, update flash settings |
| `src/esp32/EspPlatform.h` | Add `BootStateStore` class (NVS-based state tracking) |
| `src/esp32/main.cpp` | Integrate boot state check, auto-rollback logic, Wi-Fi success reset |
| `lib/auto-artnet/src/auto_artnet/WebApi.cpp` | Add system status and rollback endpoints |
| `lib/auto-artnet/src/auto_artnet/WebApi.h` | Add new endpoint declarations |
| `lib/auto-artnet/src/auto_artnet/WebUiPage.cpp` | Add "System" tab with rollback controls |

### Reuse

- **`Preferences` (NVS)**: Already used by `NvsSettingsStore` in `EspPlatform.h` — `BootStateStore` follows the same pattern
- **`App::begin()`**: Already handles corrupt settings gracefully — good model for boot-state error handling
- **WebServer setup**: Routes registered in `main.cpp` — new endpoints follow the same `server.on(path, handleRequest)` pattern
- **Web UI**: Already has tab-based navigation (Color, Presets, Keyframes, Animations, Schedule, Settings) — adding "System" tab reuses this pattern

### Steps

- [ ] Create `partitions.csv` with dual-bank layout (app0, app1, shared NVS)
- [ ] Update `platformio.ini` to reference the partition table file
- [ ] Implement `BootStateStore` in `EspPlatform.h` (read/write active slot, boot counter, swap flag)
- [ ] Add `/api/system/status` GET endpoint in `WebApi.cpp/h`
- [ ] Add `/api/system/rollback` POST endpoint in `WebApi.cpp/h`
- [ ] Integrate boot state logic in `main.cpp`:
  - Read and increment boot counter on startup
  - Auto-rollback after 5 consecutive failures
  - Reset counter on successful Wi-Fi connection
  - Handle swap request before `app.begin()`
- [ ] Add "System" tab to `WebUiPage.cpp` with slot display and rollback button
- [ ] Build and flash to both slots (manual offset swap or dual-flash script)
- [ ] Test: intentionally crash the device, verify auto-rollback

### Verification

1. **Build**: `pio run -e esp32c3` compiles without errors
2. **Initial flash**: 
   - Build firmware → `pio run -e esp32c3`
   - Flash slot 0: `pio run -e esp32c3 -t upload` (PlatformIO uses slot 0 by default)
   - Flash slot 1 (backup): `esptool.py --chip esp32c3 --port /dev/ttyXXX write_flash 0x15D000 .pio/build/esp32c3/firmware.bin`
3. **Normal operation**: Device boots, connects to Wi-Fi, web UI loads showing "slot 0"
4. **Manual rollback**: Click "Rollback" in System tab → device reboots on slot 1, shows "slot 1" in UI
5. **Auto-rollback**: 
   - Introduce `ESP.restart()` or `abort()` in `main.cpp` to simulate crash
   - After 5 reboots, device auto-switches to backup slot
6. **Settings persistence**: Settings survive rollback (shared NVS)
7. **Factory reset**: Clears NVS, resets to defaults
8. **Swap safety**: Flashing a bad version to active slot triggers auto-rollback; user can manually switch back if needed

### Risks & Mitigations

| Risk | Mitigation |
|------|------------|
| Both slots corrupted | Hard reset via BOOT button forces re-flash; USB serial still works |
| NVS corruption corrupts boot state | Boot counter uses simple int — if corrupted, treat as "unknown" and stay in current slot |
| Partition table mismatch | PlatformIO enforces consistency via `board_build.partitions` |
| Flash wear from frequent boot-state writes | NVS wear-leveling handles this; worst case ~1 write/minute during failure, ~1/30 min after recovery |
