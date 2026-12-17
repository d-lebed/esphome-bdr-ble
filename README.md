# ESPHome BDR Thermea / De Dietrich / Baxi / Remeha BLE Component (`bdr_ble`)

[![Documentation](https://img.shields.io/badge/docs-GitHub%20Pages-38bdf8?style=flat-square)](https://d-lebed.github.io/esphome-bdr-ble/)
[![Interactive YAML Configurator](https://img.shields.io/badge/configurator-Interactive%20YAML%20Builder-22c55e?style=flat-square)](https://d-lebed.github.io/esphome-bdr-ble/configurator.html)
[![Release](https://img.shields.io/github/v/release/d-lebed/esphome-bdr-ble?style=flat-square)](https://github.com/d-lebed/esphome-bdr-ble/releases)
[![License](https://img.shields.io/badge/license-Apache%202.0-blue?style=flat-square)](./LICENSE)
[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20Me%20a%20Coffee-support-FFDD00?style=flat-square&logo=buy-me-a-coffee&logoColor=black)](https://buymeacoffee.com/lebiadz)

An independent, open-source **ESPHome external component (`bdr_ble`)** for **local interoperability, energy efficiency monitoring, diagnostics, and everyday user-level control** of **BDR Thermea Group** heat pumps, condensing boilers, and thermodynamic water heaters (**De Dietrich**, **Baxi**, **Remeha**, **Brötje**, **Chappée**, **Oertli**) in **Home Assistant** over **Bluetooth Low Energy (BLE)**.

Communicates directly with the appliance's built-in **MK3 / EHC-08 / CU-GH08 Bluetooth Low Energy interface** (or external `GTW-IoT` hub) using any standard **ESP32** (`ESP32`, `ESP32-S3`, `ESP32-C3`, `ESP32-C6`) — **no cloud connection, proprietary `GTW-08` gateway, or wiring required**, and your existing **OpenTherm / R-Bus** room thermostat remains untouched.

---

## 📖 Documentation & Interactive YAML Configurator

- **📘 [Full Documentation & Setup Guide (GitHub Pages)](https://d-lebed.github.io/esphome-bdr-ble/)**
  - [Supported Boilers & Heat Pumps (`EHC-*`, `CU-*`, `SCB-*`)](https://d-lebed.github.io/esphome-bdr-ble/#compatibility)
  - [BLE Pairing & Requirements Guide](https://d-lebed.github.io/esphome-bdr-ble/#requirements)
  - [3-Step Sensor Discovery Workflow (`BDR_SNAPSHOT`)](https://d-lebed.github.io/esphome-bdr-ble/#discovery-workflow)
  - [Configuration Reference (`sensor`, `binary_sensor`, `text_sensor`, `number`, `select`, `text`, `datetime`, `button`)](https://d-lebed.github.io/esphome-bdr-ble/#configuration)
  - [Tips & Tricks (Advanced `lambda:` Examples for `AM046` & `CM030`)](https://d-lebed.github.io/esphome-bdr-ble/#tips-and-tricks)
  - [FAQ & Troubleshooting](https://d-lebed.github.io/esphome-bdr-ble/#faq)
- **⚡ [Interactive ESPHome YAML Configurator](https://d-lebed.github.io/esphome-bdr-ble/configurator.html)**
  - Browse all **3,092 BDR Thermea OBD datapoints**, filter by controller board model (`EHC-08`, `CU-08`, etc.) or paste your live `BDR_SNAPSHOT:` log from ESPHome to generate ready-to-copy YAML (with optional **Home Assistant Sub-Device** grouping via ESPHome `esphome: devices:` + `device_id:` for Main Controller, Heat Pump, DHW, Heating Circuits/Zones, and secondary CAN nodes).
- **🔬 [BDR Thermea / De Dietrich BLE Protocol Specification](./docs/PROTOCOL_SPECIFICATION.md)**
- **📋 [Changelog](./CHANGELOG.md)**

---

## Highlights

- **100% Wireless over BLE:** Leaves your physical `R-Bus` / `OpenTherm` / `L-Bus` terminals completely free.
- **Dynamic GATT UUID Discovery, Passkey Bonding & `GTW-IoT` Support:**
  - Dynamically resolves all GATT characteristic and CCCD handles by 128-bit UUID on connect (working across `EHC-08`, `EHC-16`, `CU-*`, `GTW-22`, and `GTW-IoT` attribute layouts).
  - Supports both **onboard BLE (`MK3` / `GTW-22`) with 6-digit PIN Passkey bonding** and **external `GTW-IoT` hubs without PIN** (simply omit `pin:` in YAML and press the hub button).
  - Automatically recovers from stale bonds (when a 4th paired device evicts the oldest of the gateway's 3 slots) and respects the gateway's 60-second lockout window (`90s → 180s → 300s → 600s` backoff).
  - Safe-by-default hardware access policy (`auth_level: 1..4`, default **`1` — End User**): everyday monitoring and user-level controls work at Level 1, while parameter writes (`number`, `select`, `text`, `datetime`) are restricted to **Level 1 (End User)** datapoints by default (keeping Levels `2..4` read-only for diagnostics and energy counters).
- **Monitoring & Everyday User Controls:**
  - `sensor`, `binary_sensor` & `text_sensor`: Read temperatures, water pressure, boolean status flags (`HM012`, `HM013`, `AM015`), status enums, strings, daily `TimeProgram` schedules (`parZoneTimeProgram*`, `parZoneDHWPrimaryTimeProgram*`, `parBufferTimeProgram*`, `parDhweTimeProgram*` formatted as e.g. `06:00 0 50, 07:00 1 55` or `06:00 1, 22:00 0`), and kWh energy consumption/delivery counters.
  - `number`, `select`, `text` & `datetime`: Adjust ordinary user-level settings — such as DHW comfort/eco temperature setpoints (`DP070`, `DP080`), operating modes (`DP200`, `CP320`), zone labels (`parZoneFriendlyName`, `parZoneFriendlyNameUserActivity`), daily `TimeProgram` schedules (`HH:MM <act> [<10..75>]`, read-modify-write after first read), and holiday/time `TimeOfDay` timestamps (`parZoneStartTimeHoliday`, `parZoneEndTimeHoliday`, `DP170`, `DP180`, `0x3423:01`, `AP050` via Home Assistant's native calendar/time picker + `bdr_ble.clear_datetime` action) — via `WriteConfirmedRequest 0x04` with automatic hardware range discovery from `0x502B` (via `0x502C` → `0x502D` V2 negotiation) persisted in ESP32 NVS flash (opt out per entity with `device_limits: false`) and local out-of-range write rejection.
- **On-Demand Multi-Node CAN Discovery (`button` & `bdr_ble.discover`):**
  - On first boot, quietly loads `0x502B` hardware limits for configured CAN nodes only (subsequent BLE reconnects enter polling immediately without snapshot spam).
  - Pressing the `button: platform: bdr_ble` entity (or calling the `bdr_ble.discover` automation action) probes active CAN nodes (`0x1F85:00` + `0x2001:02`), logs `BDR_SNAPSHOT:` / `BDR_SNAPSHOT[N<id>]:` lines for every detected board, and resets `Auto-Skip` / strike flags so previously skipped datapoints resume polling without a reboot or BLE reconnect.
- **Zero Firmware Bloat & High-Speed Batching:** Resolves menu codes (`AM027`, `DM001`, `AC005`, `DP070`) at compile time, batches requests via `GetListRequest (0x08)`, and automatically skips unsupported datapoints (`Auto-Skip`).

---

## Hardware Compatibility (Tested vs. Untested)

- **✅ Physically Tested & Verified:**
  - **De Dietrich Strateo R32** (`EHC-08` controller board, onboard BLE `01.00` with 6-digit PIN, RUB protocol `02.01`).
  - **Remeha Elga Ace All-in-One** (`EHC-15` hybrid heat pump/boiler via external **Remeha Home Hub `GTW-IoT`** in PIN-less mode).
- **⚠️ Theoretical / Untested Compatibility (Shared MK3 BLE / CAN-IP Platform):**
  - Other BDR Thermea appliances equipped with the **MK3 HMI / BLE module** or **GTW-IoT** (`EHC-04`, `EHC-05`, `EHC-07`, `EHC-09`, `EHC-14`, `EHC-16`, `CU-08` / `CU-GH08`, `CU-09`, `CU-16`, `CU-13`, `CU-OH02`, `CU-HW01`, `CU-EB`, `EEC-01 / SCB-*` across **De Dietrich**, **Baxi**, **Remeha**, **Brötje**, **Chappée**, and **Oertli**) share the same BLE GATT service and CANopen Object Dictionary architecture, but **have NOT been physically tested by the author**.

👉 See the **[Hardware Compatibility Table in the Documentation](https://d-lebed.github.io/esphome-bdr-ble/#compatibility)**.

---

## Quick Start

See [`example.yaml`](./example.yaml) and the **[Full Documentation](https://d-lebed.github.io/esphome-bdr-ble/#quick-start)** for complete instructions:

```yaml
external_components:
  - source: github://d-lebed/esphome-bdr-ble@v2.0.0
    components: [bdr_ble]

esp32:
  board: esp32-c6-devkitm-1
  variant: esp32c6
  framework:
    type: esp-idf

esp32_ble:
  io_capability: keyboard_only

esp32_ble_tracker:
  scan_parameters:
    active: true

ble_client:
  - mac_address: "AA:BB:CC:DD:EE:FF"
    id: boiler_ble

bdr_ble:
  id: boiler_hub
  ble_client_id: boiler_ble
  pin: !secret strateo_ble_pin  # Omit 'pin:' for external GTW-IoT hubs (no PIN); wrap leading-zero PINs in quotes ("012345") in secrets.yaml
  node_id: 1
  auth_level: 1                 # Recommended: 1 (End User — safe everyday controls & basic monitoring)

button:
  - platform: bdr_ble
    bdr_ble_id: boiler_hub
    name: "Discover CAN Nodes & Snapshot"

switch:
  - platform: ble_client
    ble_client_id: boiler_ble
    name: "Boiler BLE Connect"
    restore_mode: RESTORE_DEFAULT_ON
    entity_category: config

text_sensor:
  - platform: bdr_ble
    status:
      name: "Boiler BLE Status"
```

---

## Entity Count & ESP32 RAM Budget

`bdr_ble` has **no hard firmware limit** on the number of configured entities in YAML — `batch_size` (`16..64` auto, up to `100` protocol max) only caps items per `GetListRequest (0x08)` packet, and larger configurations are automatically split across multiple batches. Enum translation tables are stored in **Flash (`constexpr`)**, not RAM.

In practice, the real ceiling is your board's **available heap RAM** (roughly **~300–450 bytes per entity** across `DatapointRegistration`, ESPHome entity state, and Home Assistant API buffers) plus CAN/BLE poll sweep latency:

| Board | Recommended Entity Count | Notes |
| --- | --- | --- |
| **ESP32 / ESP32-C6 / ESP32-C3 (no PSRAM)** | **~50–120** comfortable *(up to ~150–200 max)* | Leaves safe heap headroom for Wi-Fi, Bluedroid BLE, Noise API, `0x502B` discovery, and OTA updates. Check `free heap` in discovery logs if going above ~120 entities and avoid extra RAM-heavy components (e.g. `web_server:`). |
| **ESP32-S3 / ESP32 (with PSRAM)** | **300+ entities** | RAM is no longer the bottleneck — CAN-bus / BLE poll sweep time is. Keep live telemetry on `10s`, settings on `30s`, and counters/schedules on `60s`–`300s` so fast groups stay responsive. |

---

## Safety, Interoperability & Limitation of Liability

This project is an **independent, open-source interoperability project** created to enable local communication between independently developed home automation software (**ESPHome** / **Home Assistant**) and existing **BDR Thermea Group** heating appliances owned by the user, with a focus on **monitoring, energy efficiency, diagnostics, and ordinary user-level controls**.

- **Ordinary User Controls vs. Safety-Critical Parameters:**
  - **Level 1 (`auth_level: 1` — End User)** covers normal homeowner controls (DHW comfort/eco setpoints, operating modes, holiday schedules) and core telemetry. Use `auth_level: 1` for everyday operation.
  - **Levels 2–4 (Installer / Service / Factory)** expose commissioning, hydraulic, compressor, and combustion-related parameters intended strictly for qualified heating technicians. End users should use `auth_level: 1` for everyday operation and treat higher levels as read-only diagnostics only; improperly modifying safety-critical settings can cause equipment damage, scalding, unsafe operation, or combustion/exhaust hazards on fuel-burning boilers. All manufacturer safety restrictions must be respected.
- **Limited Hardware Verification:** Physical testing by the author was conducted on a single **De Dietrich Strateo R32 (`EHC-08`)** heat pump, with community confirmation on a **Remeha Elga Ace All-in-One (`EHC-15` + `GTW-IoT`)**. All other models listed in the reference catalog are untested.
- **Risk of Voiding Warranty:** Connecting third-party hardware/software or authenticating with elevated privileges (`auth_level: 2..4`) may be logged by the appliance controller and **may void your manufacturer or installer warranty**.
- **EEPROM / Flash Wear Hazard:** Writing parameters (`number:` / `select:` / `text:` / `datetime:`) modifies settings stored in non-volatile controller memory (EEPROM/Flash). Writing invalid values or writing repeatedly from high-frequency automations can accelerate memory wear or cause improper system operation.
- **No Warranty & Zero Liability:** This software and documentation are provided **"AS IS"**, without warranty of any kind, express or implied. **In no event shall the author or contributors be liable for any direct, indirect, incidental, special, or consequential damages** (including equipment damage, property/water/frost damage, personal injury, unsafe appliance operation, loss of heating/hot water, or loss of manufacturer warranty) arising out of the use of this software. **You use this software entirely at your own risk.**
- **No Affiliation & Trademarks:** Not affiliated with, endorsed by, or sponsored by **BDR Thermea Group B.V.**, **De Dietrich Thermique**, **Baxi**, **Remeha**, **August Brötje GmbH**, **Chappée**, or **Oertli**. All brand and product names are trademarks of their respective owners and are used strictly for descriptive identification (*nominative fair use*).
- **Right to Interoperability & License:** Published strictly for interoperability purposes under **Articles 5, 6, and 8 of Directive 2009/24/EC of the European Parliament and of the Council** (which permit observation, study, and decompilation necessary to achieve interoperability of an independently created program, notwithstanding contrary contractual terms), **Articles 75 and 76 of the Polish Act on Copyright and Related Rights**, **Article L122-6-1 of the French Intellectual Property Code**, and **CJEU Case C-406/10**. Original source code is licensed under the [Apache License 2.0](./LICENSE).

