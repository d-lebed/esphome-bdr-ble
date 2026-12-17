# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- **Opt-In Home Assistant Sub-Devices in YAML Configurator (`docs/configurator.html`, `docs/i18n/configurator_ui_i18n.js`, `scripts/build_pages.js`, `README.md`):**
  - Added an opt-in **Group into HA Sub-Devices (ESPHome 2025.7+)** toggle (`#opt-subdevices`, persisted in `localStorage` and localized across all 28 languages) that emits `esphome: devices:` and per-entity `device_id:` mappings reflecting the heating system topology: ESP32/BLE bridge entities stay on the root ESPHome device, while Main Controller (`bdr_main_controller`), Heat Pump, Gas Burner, Domestic Hot Water, Heating Circuits (split into `Heating Zone 1`, `Heating Zone 2`, ... only when multi-zone indexed datapoints are selected, keeping non-zone arrays such as `parZoneFriendlyNameUserActivity` on `Heating Circuits`), Solar & Buffer, Inverter, Extension & Cascade, Fuel Cell, Ventilation, Network & CAN Bus, and secondary CAN nodes (`CAN Node 3 (GTW-22)`, `CAN Node 4 (SCB-10)`, etc., decoded from `0x2001:02` types when present in pasted logs) each appear as clean Home Assistant sub-devices.

### Changed
- **Controller Model Catalog Label for `EHC-14 / EHC-16` (`components/bdr_ble/obd_catalog.json`, `docs/obd_catalog.js`, `docs/index.html`):**
  - Added **Brötje BLW Eco (`EHC-16`)** to the `EHC-14 / EHC-16` controller model name, appliance list, and hardware compatibility table so Brötje BLW Eco monobloc owners on `EHC-16` boards can immediately identify the matching controller group.
- **Unbounded Configurator Bulk Selection, Expandable Table & ESP32 RAM Budget Docs (`docs/configurator.html`, `docs/i18n/`, `docs/index.html`, `README.md`):**
  - Removed the silent 100-row cap from **Select Visible** (`requestSelectVisible()` / `selectVisible()`) and updated `selVisConfirmDesc` across all 28 languages so bulk selection covers every matching pollable row.
  - Added **Show +250 more** / **Show all** controls at the bottom of the configurator table so large lists stay fast during search without a hard 250-row cutoff.
  - Added a non-blocking **ESP32 RAM budget** notice in the YAML panel above 150 selected entities and documented realistic ESP32 / ESP32-C6 (no PSRAM) vs. ESP32-S3 (PSRAM) entity and poll-interval budgets in `README.md` and `docs/index.html` (FAQ #5 across all 28 languages).
- **Uniform Per-Language Documentation i18n Files (`docs/i18n/`, `docs/index.html`, `scripts/build_pages.js`):**
  - Split `docs/i18n/index_i18n.js` (`de`, `es`, `fr`, `it`, `nl`, `pl`) into individual `docs/i18n/docs_<lang>.js` files matching the other 21 non-English documentation locales, and removed the legacy bundle loading from `docs/index.html` and `scripts/build_pages.js`.

### Fixed
- **Configurator Subsystem Classification False Positives (`docs/configurator.html`):**
  - Prioritized explicit BDR menu-code prefixes (`A*`/`P*` → Appliance/Main Controller, `H*` → Heat Pump, `D*` → DHW, `C*`/`Z*` → Zones, `G*`/`O*` → Gas/Oil Burner, `I*`/`M*` → Inverter/CHP, `E*` → Extension/Cascade, `S*`/`B*` → Solar/Buffer except `BM000` DHW, `F*` → Fuel Cell, `N*`/`X*` → Network) and replaced loose substring checks (`"io"`, `"sol"`, `"inv"`, `"vent"`) on uncoded names with strict prefixes so datapoints like `AC005` (`varApEnergyConsumptionCH`) and `AC007` (`varApEnergyConsumptionCooling`) are no longer misclassified as `EXT` (`bdr_extension`).
- **Configurator Export of `OctetString` & Composite `Struct` Datapoints (`docs/configurator.html`, Issue #6):**
  - Routed all `OctetString` datapoints (such as `HM018` / `HP014`) to `text_sensor:` (and categorized them under `Strings & TimeOfDay`) instead of falling through to numeric `sensor:`.
  - Disabled selection and YAML export for composite `Struct` tables (such as `parApMkfTrendingSelection`) across individual checkboxes, **Select Visible**, `localStorage` restore, and YAML generation, auto-migrated previously saved invalid `OctetString` `sensor` selections to `text_sensor`, and automatically disambiguated colliding entity names within the same platform (such as `HM018` and `HP014`).
- **Combined Controller Model Group Labels in YAML Configurator (`docs/configurator.html`, Issue #5):**
  - Added `getModelGroupLabel()` so the **Function Group** default option (`All {n} Function Groups for ...`) and the **Appliances on ...** info bar display the full combined controller group label (e.g. `EHC-14 / EHC-16`, `EHC-08 / EHC-06`, `EHC-07 / EHC-12 / EHC-15`) instead of only the internal catalog key (`EHC-14`, `EHC-08`, `EHC-07`).

---

## [2.0.0] - 2026-12-15

### Breaking Changes
- **Default `auth_level` changed from `4` to `1` (`End User`):** Configurations that omit `auth_level:` now authenticate at Level 1. If you poll Level 2–3 read-only diagnostic sensors or energy delivery counters (such as `AC008`, `AC009`, `AC013`, or `varApTotalEnergyDelivery`), explicitly set `auth_level: 2` or `auth_level: 3` in your `bdr_ble:` block.
- **Parameter writes restricted to Level 1 (`End User`):** Outgoing writes (`number`, `select`, `text`, `datetime`, and `queue_write_datapoint()`) are now permitted only for Level 1 (`End User`) datapoints. Elevated levels (`2..4`) remain available strictly for read-only diagnostics and energy monitoring.
- **Removed duplicate translated `README.<lang>.md` files:** Consolidated documentation into a single English `README.md` alongside the full 28-language GitHub Pages documentation site.

### Added
- **Crawlable HTML `<a href>` Language Links (`docs/index.html`, `docs/configurator.html`, `docs/i18n/lang_picker.js`, `scripts/build_pages.js`):**
  - Added a static `<nav class="footer-langs">` block of `<a href="..." hreflang="..." lang="...">` links to all 28 language versions in every pre-rendered `index.html` footer so search engines can crawl all 56 localized documentation and configurator pages directly without relying on JavaScript or sitemap fetching.
  - Updated `initBdrLangPicker()` to render `<a href="..." hreflang="...">` links (supporting normal open-in-new-tab modifier clicks) on static pre-rendered pages while keeping SPA fallback buttons for local `file://` usage.

### Changed
- **Safe Level 1 Defaults & Read-Only Enforcement for Elevated Levels (`components/bdr_ble/`):**
  - Changed the default `auth_level` from `4` to `1` (`End User`) so out-of-the-box configurations connect with standard homeowner permissions.
  - Restricted parameter writes (`number`, `select`, `text`, `datetime`, and `queue_write_datapoint()`) to **Level 1 (`End User`)** datapoints, preventing accidental modification of Level 2–4 commissioning/service settings while keeping elevated levels available for read-only diagnostics and energy monitoring.
  - Added host C++20 unit tests in `tests/test_bdr_protocol.cpp` covering the Level 1 write guard.
- **Documentation, Examples & 28-Language Site Polish (`README.md`, `example.yaml`, `docs/`, `scripts/build_pages.js`):**
  - Updated `example.yaml` to a complete, standalone Level 1 (`End User`) configuration with native catalog parameter names, `api:` / `wifi:` sections for `time: homeassistant`, and ESPHome 2027.7-compliant entity names.
  - Clarified documentation, safety guidance, and configurator tooltips across all 28 languages to highlight monitoring, energy efficiency, local interoperability, and the distinction between everyday Level 1 user controls and read-only Level 2–4 diagnostics.
  - Updated `docs/configurator.html` so Level 2–4 parameters default to read-only platforms (`sensor` / `text_sensor` / `binary_sensor`) when selected, and display a localized warning banner (with a one-click **Switch to Read-Only** button) if any Level 2–4 parameter is manually switched to a writable platform.

### Removed
- **Duplicate Translated `README.<lang>.md` Files:**
  - Removed `README.de.md`, `README.es.md`, `README.fr.md`, `README.it.md`, `README.nl.md`, `README.pl.md`, and `README.ru.md` in favor of the single English `README.md` and the full 28-language GitHub Pages documentation site; updated `scripts/build_pages.js` so all site GitHub links point directly to the repository root.

---

## [1.9.2] - 2026-12-03

### Added
- **Documentation — Advanced Tips & Tricks Section (`docs/index.html`, `docs/i18n/`, `README.md`):**
  - Added a dedicated `#tips-and-tricks` section (localized across all 28 supported languages) to the documentation site explaining why `bdr_ble` intentionally keeps read-only `Signal` datapoints non-writable (unpredictable consequences and model/firmware-dependent behavior) while providing advanced C++ `lambda:` (`queue_write_datapoint()`) examples for `AM046` (`0x504E:00`, external/internet outdoor temperature, ~2 h 52 min timeout) and `CM030` (`0x5404:01`, live room temperature feeding the controller's built-in room-influence regulator, 2-minute fail-safe timeout).
- **Plain-Text `sitemap.txt` Output in Static Pages Build (`scripts/build_pages.js`):**
  - Generated `sitemap.txt` containing all 56 localized documentation and configurator URLs alongside `sitemap.xml` as an alternative sitemap format for Google Search Console on GitHub Pages.

### Changed
- **Configurator Selection Action Controls & Confirmation Dialogs (`docs/configurator.html`, `docs/i18n/configurator_ui_i18n.js`):**
  - Moved **Select Visible**, **Clear Selection**, and **Reset Defaults** out of the top header bar into their own dedicated action block on the same row as the appliance snapshot controls in the left filter panel.
  - Added localized confirmation modals (matching **Clear Snapshot**, with focus defaulting to **Cancel** and `Esc`/backdrop dismiss) for **Select Visible**, **Clear Selection**, and **Reset Defaults** across all 28 supported languages.

### Fixed
- **Extended `0x502B` Snapshot Descriptor Timeout & Retry Budget (`bdr_protocol.h`, `bdr_ble.cpp`):**
  - Increased the per-request timeout for `0x502B` (`varApMenuDescriptor`) reads during `STATE_READING_SNAPSHOT` from `4 s` to `12 s` (`SNAPSHOT_DESCRIPTOR_TIMEOUT_MS = 12000`, via `compute_snapshot_request_timeout_ms()`) while keeping the fast `4 s` timeout for CAN node and structure probes (`0x1F85`, `0x2001:02`, `0x502C`, `0x502D`).
  - Raised the retry limit for timed-out or `0x08000000`-busy `0x502B` blocks from `1` to `2` (`SNAPSHOT_MAX_RETRIES = 2`), ensuring reliable discovery of large descriptor tables (>300 datapoints, e.g. Remeha Elga Ace `EHC-07`).
- **Bounded `Auto-Skip` Strikes for Never-Succeeded `0x502B` Datapoints & Rate-Limited Transient Abort Warnings (`bdr_protocol.h`, `bdr_registry.cpp`):**
  - Differentiated permanent SDO abort handling across four tiers via `compute_unsupported_strike_limit()`:
    - Write-only objects (`0x06010001` `SDO_ABORT_WRITE_ONLY`) disable read polling immediately (`1` strike) while leaving outgoing `WriteConfirmedRequest (0x04)` writes fully enabled.
    - Previously succeeded datapoints (`ever_succeeded == true`) remain active indefinitely across transient bus/ODU outages, with `WARN` logs rate-limited to strike `1` and every `30`th strike (`DEBUG` in between) and an `INFO` recovery log emitted when valid readings resume.
    - Never-succeeded `0x502B`-advertised datapoints now allow up to `10` consecutive permanent-abort strikes (`MAX_CONSECUTIVE_UNSUPPORTED_DISCOVERED = 10`) before `Auto-Skip` disables polling, preventing unpopulated or write-only `0x502B` entries from polluting `GetList` and spamming warnings indefinitely.
    - Unknown datapoints (not in `0x502B` at `<= auth_level`, never succeeded) keep the existing `3`-strike limit (`MAX_CONSECUTIVE_UNSUPPORTED = 3`).
  - Documented in `README.md`, `docs/index.html`, and `docs/PROTOCOL_SPECIFICATION.md` that pressing the `button: platform: bdr_ble` entity (or calling `bdr_ble.discover`) also resets `Auto-Skip` and strike flags to resume polling without rebooting.
- **Publish `NAN` (`unknown`) When Boiler Returns Invalid/Unset Sentinels (`bdr_protocol.h/.cpp`, `bdr_registry.cpp`):**
  - Extended `decode_numeric_datapoint()` with an `out_is_sentinel` flag distinguishing explicit valid-length BDR invalid/unplugged/expired sentinels (`0xFF`, `-128`, `0xFFFF`, `-32768`, `0xFFFFFFFF`, `INT32_MIN`, and undefined 1-byte `0xFF` on multi-state enums) from malformed/wrong-length frames.
  - When a `sensor` or `number` entity previously held a finite value and the appliance later returns an explicit invalid/unset sentinel (e.g., an expired `AM046` internet outdoor temperature or an unplugged sensor), `dispatch_datapoint_value()` now publishes `NAN` once to transition Home Assistant cleanly to `unknown` instead of silently preserving stale values until ESP reboot.
  - Added host C++20 unit tests in `tests/test_bdr_protocol.cpp` covering sentinel vs. wire-length mismatch detection across all numeric/enum types.

---

## [1.9.1] - 2026-12-01

### Fixed
- **Do Not Drop Incoming Read Values Against `0x502B` `min`/`max` Bounds (Issue #3):**
  - Removed read-side `0x502B` `min`/`max` bounds rejection from `decode_numeric_datapoint()` (`bdr_protocol.h/.cpp`, `bdr_registry.cpp`) so valid telemetry signals whose firmware `0x502B` descriptor reports a mismatched range (such as `HM031` `0x431F` and `HM032` `0x4320` on Remeha Elga Ace reporting `0..1000` for `0.001`-scaled COP values like `3546`) are no longer silently dropped.
  - Preserved exact `0x502B` wire-length checks, standard BDR invalid/unplugged sentinels (`0xFF`, `-128`, `0xFFFF`, `-32768`, `0xFFFFFFFF`, `INT32_MIN`), counter jump protection, and `0x502B` `min`/`max`/`step` enforcement on writable `number:` / `select:` UI limits and writes.

---

## [1.9.0] - 2026-11-30

### Added
- **Daily Schedule (`TimeProgram`) `text_sensor` & Writable `text` Support (`obd_catalog.json`, `obd.py`, `bdr_protocol.cpp`, `bdr_registry.cpp`, `text/`, `docs/configurator.html`):**
  - Tagged all 63 daily schedule datapoints (`parZoneTimeProgram*1..4`, `parZoneDHWPrimaryTimeProgram*1..3`, `parBufferTimeProgram*`, `parDhweTimeProgram*`) with dedicated type `TimeProgram` (`BDR_TYPE_TIME_PROGRAM = 10`) in `obd_catalog.json` and `docs/obd_catalog.js` while keeping other composite `Struct` tables safely rejected.
  - Implemented compact, locale-independent 19-byte `TimeProgram` decoding (`06:00 0 50, 07:00 1 55`, `06:00 1, 22:00 0` when temp is 0, or `Empty`), parser (`parse_time_program`), and read-modify-write encoder (`encode_time_program`) for writable `text:` entities: enforces initial read before allowing writes, validates `0..6` unique 10-minute slots (`00:00..24:00`), activity `0..15`, and explicit temperatures in `[10.0, 75.0] °C`, preserves omitted temperatures and untouched trailing slots from the last-read 19-byte buffer, skips no-op writes, and adds `text (rw)` / `text_sensor (ro)` support in `docs/configurator.html` plus full unit tests in `tests/test_bdr_protocol.cpp`.
- **Static Pre-Rendered 28-Language GitHub Pages Build & Multilingual SEO (`scripts/build_pages.js`, `.github/workflows/pages.yml`):**
  - Added a zero-dependency Node.js static site generator (`scripts/build_pages.js`) and GitHub Actions Pages workflow (`.github/workflows/pages.yml`) that pre-renders all 28 language versions of both the documentation (`/<lang>/`) and interactive YAML configurator (`/<lang>/configurator.html`) with localized `<title>`, `<meta description>`, OpenGraph/Twitter tags, `<link rel="canonical">`, 29 `<link rel="alternate" hreflang="...">` tags, and a full multilingual `sitemap.xml` (56 URLs with `xhtml:link` alternates).
  - Updated `docs/index.html`, `docs/configurator.html`, localized `README.<lang>.md` links, JSON-LD `url`, and GitHub repository links on localized Pages (`de`, `es`, `fr`, `it`, `nl`, `pl`, `ru` → `README.<lang>.md`) to stay on each language's own URL while preserving `?lang=` bookmark redirects and standalone local `file://` usage.

### Changed
- **Fully Responsive Documentation Layout & Mobile Navigation (`docs/index.html`, `docs/i18n/lang_picker.js`):**
  - Replaced the wrapping multi-row sticky navbar on mobile/tablet (`<= 920px`) with a compact single-row 59 px header (brand + language picker + `☰` hamburger button) and a slide-down mobile navigation drawer with backdrop and `Esc`/link auto-close; hid redundant top section links on `921px..1480px` desktop widths where the sticky left TOC is already visible, eliminating horizontal navbar overflow in long languages.
  - Fixed mobile horizontal page scrolling by switching the single-column `.layout` grid to `minmax(0, 1fr)`, adding `min-width: 0` and `overflow-x: clip`, wrapping long inline `<code>` tokens (`overflow-wrap: anywhere`), keeping `<pre>` code blocks and `.table-scroll` tables smoothly scrollable inside their containers, and making the mobile Table of Contents collapsible (`41 px` collapsed bar).
- **Custom Viewport-Aware 28-Language Picker (`docs/i18n/lang_picker.js`):**
  - Replaced the native `<select>` language dropdown in `docs/index.html` and `docs/configurator.html` with a lightweight custom multi-column popover picker appended to `document.body`, eliminating Safari macOS AppKit emoji lag and browser-window overflow while displaying all 28 languages simultaneously without scrollbars on laptop/desktop screens.

### Fixed
- **Desktop Navbar Language Picker Order (`docs/index.html`):**
  - Restored the desktop (`> 920px`) navbar item order so the language picker sits to the left of the action buttons (`Open YAML Configurator`, `GitHub`, `Buy Me a Coffee`) using `display: contents` + flex `order` while keeping the compact mobile header and slide-down drawer intact (`<= 920px`).
- **Missing `data-i18n` Localization on `datetime` Documentation Section:**
  - Added `data-i18n="cfg_datetime_title"` and `data-i18n="cfg_datetime_desc"` to section `8. Writable Date & Time Parameters` in `docs/index.html` and added translations across all 27 non-English documentation bundles (`docs/i18n/index_i18n.js` and `docs/i18n/docs_*.js`).

---

## [1.8.0] - 2026-11-29

### Added
- **Full 28-Language Web Documentation & Configurator Localization + Russian README:**
  - Exported all 21 remaining localized OBD datapoint, Function Group, and Enum dictionaries (`bg`, `cs`, `da`, `el`, `et`, `fi`, `hr`, `hu`, `lt`, `lv`, `nb`, `pt`, `ro`, `ru`, `sk`, `sl`, `sr`, `sv`, `tr`, `uk`, `zh`) to `docs/i18n/<lang>.js` (bringing total support to all 28 languages), extracted the base English OBD catalog from inline `docs/configurator.html` into `docs/obd_catalog.js` (cutting `configurator.html` from ~1 MB to ~98 KB), and pretty-printed all catalog JS bundles line-by-line for clean Git diffs.
  - Added localized interactive configurator UI strings for all 21 new languages in `docs/i18n/configurator_ui_i18n.js`, added a **"Use English `name:` in YAML"** checkbox in `docs/configurator.html` (generating clean English Home Assistant `entity_id`s while keeping the UI and YAML comments in the selected language), improved the filter panel layout (non-wrapping Subsystem/Physical Type/Class dropdown row, a dedicated full-width search bar at the bottom of the filter controls, circular `i` tooltips for Access Level and Function Group descriptions, snapshot-aware Function Group dropdown filtering, and a prominent **"Paste Appliance Snapshot"** button opening a multi-line modal with discovery button YAML instructions, live localized parsing, active status/CAN-node bar, Edit button, and confirmation dialog before clearing), and wired lazy-loaded documentation translations (`docs/i18n/docs_<lang>.js`) into `docs/index.html` and `docs/configurator.html` with Norwegian `no` → `nb` browser locale auto-detection.
  - Added [`README.ru.md`](./README.ru.md) (Russian) and updated the language switcher bar across all `README*.md` files.
- **Cross-Interval Poll Coalescing & Phase-Locked Scheduling:**
  - Poll groups now advance on a drift-free, wraparound-safe phase-locked grid (`advance_poll_cycle_anchor`) with a bounded early-coalescing lead window (`min(10% of interval, 1 s)`).
  - When multiple intervals coincide (e.g. `10s + 30s` every 30 s, or `10s + 30s + 60s` every 60 s), their due datapoints are packed together into shared `GetListRequest` batches up to `batch_size` and the RX byte budget, cutting BLE round-trips while keeping priority writes and `single_read_only` fallbacks intact.
- **Configurable & Auto-Scaled `GetList` Batch Size (`batch_size:` Hub Option):**
  - Added optional `batch_size:` on `bdr_ble:` accepting `auto` (default) or an integer `1..100` (`1` forces sequential single-read `0x00` polling).
  - In `auto` mode, `bdr_ble` automatically selects a BLE-safe batch size based on total configured datapoints (`≤ 24 → 16`, `25..64 → 32`, `65..128 → 48`, `> 128 → 64`), scales the estimated response byte budget proportionally (`15 B/item`, clamped to `240..1518 B`), pre-allocates `tx_frame_buf_` accordingly, and scales the `GetList` timeout above 32 items (`4 s + 60 ms` per extra item).

### Changed
- **ESP32 Heap Hardening for Large `0x502B` Scans & High Entity Counts:**
  - Pre-allocates `DirectChannelTransport::rx_reassembly_buf_` to its full `MAX_RX_REASSEMBLY_LEN` (4096 B) once during `setup()` so `ESP_GATTC_NOTIFY_EVT` never reallocates when receiving >2 kB `0x502B` blocks under a fragmented heap.
  - Skips collecting raw `discovered_snapshots_` vectors during the quiet once-per-boot metadata scan (only accumulating them during on-demand discovery) and releases their heap capacity immediately after `BDR_SNAPSHOT` logging finishes.
  - Logs free heap and largest contiguous block when starting on-demand discovery (and at `DEBUG` level during boot metadata loading).

### Fixed
- **Strict `{0, 1}` Boolean Enum Detection & Invalid `0xFF` Sentinel Rejection:**
  - Tightened `is_boolean_enum_table()` to require an exact `{0, 1}` key set (both `0` and `1` present, no other values) instead of matching any enum containing `1` without `0xFF`, preventing 1-byte `0xFF` invalid/unplugged sentinels on multi-state enums from being rewritten to option `1`.
  - 1-byte `0xFF` values on non-boolean enums that do not explicitly define `0xFF` are now rejected as invalid readings instead of publishing `255` / `ON`.
- **Bounded RUB Re-Authentication on `0x06010000` & Granted `RUB_ACK` Level Enforcement:**
  - Recorded the authorization level actually granted in `RUB_ACK` (`payload[7]`) and clamped effective authorization checks (`0x502B` sub-index filtering, `handle_access_denied_()`, and `mark_datapoint_unsupported()`) to `min(configured, granted)`.
  - Guarded `0x06010000` (`Unsupported Access`) RUB re-authentication per datapoint (`access_reauth_tried`, cleared on a successful read) and per sweep (`MAX_ACCESS_DENIED_REAUTHS = 2`), preventing unbounded re-authentication loops when a `0x502B`-advertised datapoint repeatedly denies access.
- **Partial `GetListResponse` Continuation:**
  - Accepted partial `GetListResponse` (`0x09`) frames with `0 < count <= expected_list_count` and matching first datapoint, dispatching the returned prefix and rewinding active sweep cursors so the next poll tick fetches the remaining tail items.
- **Commit Write Queue, Readback & Sweep Cursors Only After GATT TX Succeeds:**
  - Deferred clearing `pending_readback_`, popping `write_queue_`, and advancing `PollGroup::sweep_cursor` until `send_read_param_()`, `send_write_param_()`, or `send_get_list_batch_()` returns `true` (with `MIN_TX_INTERVAL_MS` retry pacing on TX failure), preventing silent loss of writes, readbacks, or poll batches during transient BLE congestion.
- **Signed `-1` Hardware Bounds in `0x502B` Descriptors:**
  - Updated `0x502B` descriptor limit detection and `check_signed_bounds()` to treat limits on signed types (`I8`/`I16`/`I32`) as absent only when *both* `min` and `max` equal `0xFFFFFFFF`, preserving valid signed bounds where `min` or `max` is `-1` (`0xFFFFFFFF`).
- **Prevent Permanent Disabling of Known-Working or `0x502B`-Advertised Datapoints on Transient SDO Aborts:**
  - `BdrDatapointRegistry::mark_datapoint_unsupported()` no longer disables polling (`unsupported = true`) for datapoints that have already succeeded (`ever_succeeded`) or are advertised by the appliance in `0x502B` at `<= auth_level`, preventing transient ODU↔IDU bus glitches from silently killing active sensors (such as `HM009` / `HM012`) mid-session.
  - Unknown datapoints (neither `ever_succeeded` nor present in `0x502B`) now require 3 consecutive permanent-abort strikes (`MAX_CONSECUTIVE_UNSUPPORTED = 3`, reset on any successful read) before Auto-Skip disables them.
  - Fixed `handle_access_denied_()` to treat Level 1 `0x502B` datapoints (`discovered_level > 0` instead of `> 1`) as known-accessible when evaluating `0x06010000` (`Unsupported Access`) responses.
  - Triggering on-demand discovery (`button: platform: bdr_ble` / `bdr_ble.discover`) now resets `unsupported`, `single_read_only`, and strike flags via `BdrDatapointRegistry::reset_polling_flags()` so previously skipped datapoints resume polling without requiring a BLE reconnect.

---

## [1.7.0] - 2026-11-27

### Added
- **Writable Date & Time Picker Platform (`datetime` & `bdr_ble.clear_datetime` Action):**
  - Added `components/bdr_ble/datetime/` platform (`esphome::datetime::DateTimeEntity`, single & grouped `datetimes:` syntax) for reading and editing writable 6-byte CANopen CiA 301 `TimeOfDay` parameters in Home Assistant via the native calendar + clock picker — including holiday schedules (`parZoneStartTimeHoliday`, `parZoneEndTimeHoliday`, `DP170`, `DP180`), temporary mode-change end timestamps (`0x3423:01` / `parZoneEndTimeModeChange`, `DP190`), and appliance clock (`AP050`).
  - Added `encode_time_of_day()` and `decode_time_of_day_parts()` in `bdr_protocol.h/.cpp` with full Gregorian calendar validation (`1984-01-01` .. `2163-06-05`) and host C++20 round-trip unit tests.
  - Added `bdr_ble.clear_datetime` automation action (`BdrBleDateTime::clear()`) to reset a timestamp back to all zeros (`00 00 00 00 00 00`, clearing Home Assistant state back to `Unknown` / `Not set`), plus a compile-time warning if `datetime:` is configured without a `time:` component for local timezone alignment.
  - Updated `docs/configurator.html` to include writable `TimeOfDay` parameters in the **Writable** tab with `datetime (rw)` / `text_sensor (ro)` selection and automatic `datetime:` (and `time:`) YAML generation.
- **BLE RSSI Troubleshooting FAQ:**
  - Added a localized FAQ entry across `docs/index.html` and all 7 languages in `docs/i18n/index_i18n.js` explaining how to diagnose frequent BLE disconnects (`rsn 0x8` / `rsn 0x3e` / `status=0x85`) using ESPHome's `ble_client` `type: rssi` sensor and keep connected RSSI above `-80 dBm`.

### Fixed
- **Unset `TimeOfDay` Timestamp Formatting:**
  - `decode_time_of_day()` now reports all-zero 6-byte CiA 301 `TIME_OF_DAY` payloads (`days == 0` and `ms == 0`, used by BDR controllers for unconfigured holiday/override timestamps such as `parZoneStartTimeHoliday`, `parZoneEndTimeHoliday`, `DP170`, `DP180`, and `0x3423:01`) as `"Not set"` instead of `"00:00"`. Non-zero dates continue to render as `"YYYY-MM-DD HH:MM"` (or `"YYYY-MM-DD HH:MM:SS"`), and time-only payloads (`days == 0, ms > 0`) as `"HH:MM"` / `"HH:MM:SS"`.

---

## [1.6.0] - 2026-11-24

### Added
- **On-Demand CAN Node & `0x502B` Discovery (`button` Platform & `bdr_ble.discover` Action):**
  - Added `components/bdr_ble/button/` (`button: platform: bdr_ble`) and the `bdr_ble.discover` ESPHome automation action (plus `BdrBleComponent::start_discovery()`).
  - Triggering discovery probes CANopen `0x1F85:00` (node count `N`) and `0x2001:02` (`parApDeviceInfoType`) on the default node and slave nodes `3..min(N, 16)`, logs all responding CAN node IDs with hardware type codes, automatically reads `0x502B` across **every** detected node, and outputs chunked `BDR_SNAPSHOT:` / `BDR_SNAPSHOT[N<id>]:` log lines on demand instead of dumping on every BLE reconnect.
- **Official-Sequence `0x502C` → `0x502D` Menu Structure Selection & Multi-Node `0x502B` Limits:**
  - Before reading `0x502B` on each CAN node, `bdr_ble` now reads `0x502C:00` (`varApSupportedMenuStructure`), verifies V2 (`0x02`) support, and writes `0x502D:00 = 0x02` (`varApUsedMenuStructureVersion`), preventing `0x08000000` (General Error) rejections on cold-rebooted controllers (such as Confida 40).
  - Filters `0x502B` sub-indices by configured `auth_level` (`((sub - 1) % 5) + 1 <= auth_level`) to avoid wasted NACK round-trips, retries timed-out or `0x08000000`-busy `0x502B` blocks once, and loads `0x502B` metadata quietly once per boot across all configured `node_id`s (with subsequent BLE reconnects entering `STATE_READY` immediately).
- **NVS Flash Persistence for Learned `0x502B` Limits (`number` & `select`):**
  - `BdrBleNumber` and `BdrBleSelect` now persist learned `0x502B` hardware limits (`min`/`max`/`step` for `number`, allowed `[raw_min..raw_max]` bounds for `select`) to ESP32 NVS flash (`ESPPreferenceObject`, written only when values change) and restore them in `setup()` (`setup_priority::DATA`) before Home Assistant connects to the Native API.
  - Added optional `device_limits: true/false` (default `true`) per entity on `number:` and `select:` so users can opt out when enforcing custom manual YAML bounds or full enum option lists.
- **Local Range Guard in `BdrBleNumber::control()`:**
  - Rejects non-finite and out-of-range numeric writes locally against `0x502B` hardware bounds (or configured YAML bounds when `device_limits: false`) and immediately restores the current valid state in Home Assistant without sending invalid writes over BLE.
- **Multi-Node `BDR_SNAPSHOT[N<id>]:` Support in Web Configurator (`docs/configurator.html`):**
  - Parses secondary-node `BDR_SNAPSHOT[N<id>]:` lines alongside default-node `BDR_SNAPSHOT:` lines, synthesizes per-node datapoint rows with `Node <id>` badges and a CAN node filter dropdown, appends `(Node <id>)` to generated secondary-node entity names to prevent duplicate Home Assistant entity names, and automatically emits `node_id: <id>` in the generated ESPHome YAML.

### Changed
- **Deprecated `log_snapshot:` Hub Option:**
  - `BDR_SNAPSHOT` output is now triggered on demand via `button: platform: bdr_ble` or the `bdr_ble.discover` action instead of automatically on every BLE reconnect (`log_snapshot:` remains accepted with a deprecation warning for backward compatibility).
- **Encapsulated Entity Trait Updates & Subpackage Build Guards:**
  - Moved `0x502B` trait mutation and dynamic `select` option filtering out of `BdrDatapointRegistry` into `BdrBleNumber::apply_device_limits()` and `BdrBleSelect::apply_device_bounds()`.
  - Added component-specific `USE_BDR_BLE_NUMBER` and `USE_BDR_BLE_SELECT` compile defines so configuring an unrelated ESPHome `number:` or `select:` platform alongside `bdr_ble` never breaks header inclusion.

### Fixed
- **Active BLE Link Recovery, Dynamic RX Liveness Watchdog & PIN-Less GATT Discovery Timeout:**
  - Added clean GATT disconnect recovery (`STATE_CLOSING` via `BLEClientBase::disconnect()` with a 5 s fallback) so stalled `STATE_AUTH_FAILED` sessions, repeated multi-fragment TX stalls, silent zombie BLE links, and consecutive timeouts persisting past RUB re-authentication force a clean BLE reconnect instead of looping indefinitely on a wedged GATT connection.
  - Added a dynamic `STATE_READY` RX liveness watchdog (`max(180 s, 4 * shortest_poll_interval + 30 s)`, automatically disabled when no polled datapoints are active) to detect silent links without false positives on slow-polling or discovery-only configs.
  - Prevented GATT service discovery timeouts in PIN-less `GTW-IoT` mode (or after encryption has already succeeded) from triggering `handle_pairing_failure_()` and its 90 s BLE pairing lockout.
  - Deferred mid-session `RUB v2.01` re-authentication on `0x06010000` (`handle_access_denied_()`) out of `ESP_GATTC_NOTIFY_EVT` into `loop()` and replaced the private Bluedroid `BTA_GATTC_WriteCharValue` Service 3 trigger call with ESP-IDF's public `esp_ble_gattc_write_char_descr(..., 0, nullptr, ...)`.
- **4 kB DirectChannel RX Reassembly Limit:**
  - Raised `DirectChannelTransport::MAX_RX_REASSEMBLY_LEN` from `2048` to `4096` bytes so large `0x502B` descriptor blocks (>2 kB, e.g. ~2.3 kB / 148 entries on Node 4) are no longer dropped during reassembly.
- **Un-Sign-Extended Negative Minimums in `0x502B` Descriptors:**
  - Properly sign-extends 8-bit (`I8`) and 16-bit (`I16`) signed bounds packed without sign-extension in the 32-bit `0x502B` descriptor field (e.g. `0x0000F63C` for `-2500` on Node 4 / SCB extension boards) instead of silently dropping those hardware bounds.
- **Slash Character (`'/'`) Sanitization in Default & Generated Entity Names:**
  - Replaced ASCII `'/'` with Unicode Fraction Slash (`'⁄'`, `U+2044`) in `obd.py` default entity names and in `docs/configurator.html` generated `name:` fields so catalog parameters containing `'/'` (e.g. `GP010`, `AP025`, `AP068`, `HP017`, `SP275`) do not trigger ESPHome sub-device hierarchy warnings or fail schema validation in ESPHome `2027.7.0+`.

---

## [1.5.1] - 2026-11-22

### Fixed
- **GTW-IoT / DirectChannel `GetListRequest` & Session Stability (Issue #2):**
  - Removed unsupported CAN-IP v2.00 per-node channel upgrade (`02 00 00 02 04 00`) frames over BLE DirectChannel (`RUB v2.01` auth with `0xFF` already unlocks all nodes; sending `0x04` on `STATE_READY` entry timed out and could wedge `GTW-IoT` hubs until reboot).
  - Removed the invalid `GetListRequest` `v2.01` (`02 01 00 00 08 03`) fallback header; `GetListRequest (0x08)` now always uses the canonical `v2.00` (`02 00 00 00 08 00`) header and retries once before falling back to single-read polling.
  - Waits for chunked `BDR_SNAPSHOT` logging to finish before starting `STATE_READY` polling so snapshot output remains contiguous and gateways get a clean pause after `0x502B:15`.
  - Deferred post-write readbacks (`WritePosAck`/`WriteNegAck`/write timeout) and pending `RUB_AUTH_REQ` transmissions to `loop()` so fast BLE notifications arriving before `ESP_GATTC_WRITE_CHAR_EVT` never fail with `DirectChannel TX rejected (tx_in_progress=1)`.
  - Verified the descriptor handle in `ESP_GATTC_WRITE_DESCR_EVT` during `STATE_SUBSCRIBING` so duplicate CCCD writes cannot skip the next characteristic subscription.
  - Required strict `min < max` when adopting `0x502B` descriptor bounds so read-only signals/counters with `0..0` bounds never reject non-zero values, and added explicit warning logs on `ReadRequest` and confirmed `GetListRequest` timeouts.
- **Dynamic `0x502B` Select Option Filtering & Range Guard:**
  - Dynamically filters `select:` entity options from each appliance's live `0x502B` `min..max` descriptors at runtime (just like `number:` limits), avoiding hardcoded per-parameter enum subsets across different controllers while excluding non-writable runtime states (such as `Temporary` on `CP320` / `DP200`).
  - Added a runtime `0x502B` hardware range guard in `BdrBleSelect::control()` to reject out-of-range enum writes with a clear warning and restore the current valid state before transmitting.

---

## [1.5.0] - 2026-11-20

### Added
- **Chunked `BDR_SNAPSHOT` Logging & `log_snapshot` Option:**
  - Added `log_snapshot: true/false` (default `true`) on the `bdr_ble:` hub. Snapshot log lines (`BDR_SNAPSHOT:...`) are now emitted at most 2 lines per `loop()` tick on each BLE connection, eliminating the `>300 ms` `ble_client` main-loop blocking warning.
- **Raw Unregistered Hex Datapoint Type Override (`type:`):**
  - Added optional `type:` (`U8`, `I8`, `U16`, `I16`, `U32`, `I32`, `Enum`, `VisibleString`, `OctetString`, `TimeOfDay`) on platform items to allow polling/testing newly discovered `BDR_SNAPSHOT` hex indices not yet present in `obd_catalog.json`.
- **Multi-Node CAN Channel Authorization Upgrade (`FUNC = 0x04`):**
  - Automatically sends CAN-IP per-node channel upgrade (`02 00 00 02 04 00 <node_id> <auth_level>`) when a secondary `node_id` returns `SDO_ABORT_UNSUPPORTED_ACCESS (0x06010000)`.
- **Disconnect Staleness Reporting (`NAN`):**
  - Publishes `NAN` (`unavailable`) to numeric `sensor` entities if the BLE session remains disconnected for more than 90 seconds or enters pairing lockout backoff.
- **Host C++20 Unit Test Suite (`tests/test_bdr_protocol.cpp`):**
  - Added standalone host unit tests verifying CRC-16/MODBUS framing, 32-round TEA test vectors, numeric/bounds codecs, UTF-8 safe truncation, 6-byte CiA 301 `TimeOfDay` decoding, SDO abort classification, and `DirectChannelTransport` multi-segment framing.

### Changed
- **Modular 4-Layer C++ & Shared Python Schema Architecture:**
  - Split `components/bdr_ble/` into `bdr_protocol.h/.cpp` (pure codecs/crypto), `bdr_transport.h/.cpp` (`DirectChannelTransport` TX/RX segmentation & CRC), `bdr_registry.h/.cpp` (`BdrDatapointRegistry` global deduplication, `0x502B` descriptors, Flash enum lookup, and entity dispatch), `bdr_ble.h/.cpp` (BLE GATT/GAP lifecycle, Service 3 + RUB auth, and `ActiveRequest` transaction orchestration), and `schema_helpers.py`.
- **Zero-Heap Flash `EnumEntry` Tables:**
  - Replaced heap-allocated `std::map<uint64_t, std::string>` enum translation maps and `BdrBleSelect` option maps with `static constexpr EnumEntry` arrays in Flash (`.rodata`), emitted once per unique OBD enum table.
- **Global Cross-Group Datapoint Deduplication & Byte-Budgeted `GetList`:**
  - Deduplicates `(node_id, index, sub_index)` across all poll groups (promoting shared parameters to the fastest requested `update_interval` and preserving non-trivial `scale` factors) and caps `GetListRequest (0x08)` batches at both 16 items and `<= 240` estimated RX bytes.

### Fixed
- **`GetListResponse (0x09)` Request Correlation & Smart SDO Abort Classification:**
  - Validates incoming `GetListResponse` frames against the active `ActiveRequest` count and first datapoint, enforces a 500 ms post-timeout cooldown, and distinguishes permanent unsupported SDO aborts (`0x06020000`, `0x06090011`, `0x06010001`) from `GetList`-incompatible aborts (`0x06040043`, `0x06070010`) and transient CAN timeouts (`0x05040000`, `0x08000000`) so transient timeouts never permanently degrade batch polling into `single_read_only`.
- **Hardware `0x502B` Wire-Size & Min/Max Bounds Validation:**
  - Removed the hardcoded `0x30000000` `U32`/`I32` range heuristic in `decode_numeric_datapoint()` and replaced it with exact `0x502B` `dp_len` wire-length checking, hardware `[raw_min, raw_max]` range validation, and a single-cycle jump guard for `total_increasing` counters.
- **Zero `REG_FOR_NOTIFY after services released` Warnings on Connect:**
  - Holds `ClientState::CONNECTED` during GATT discovery and drives notification registration and CCCD descriptor writes deterministically via `ESP_GATTC_REG_FOR_NOTIFY_EVT` and `ESP_GATTC_WRITE_DESCR_EVT` after link encryption before transitioning to `ClientState::ESTABLISHED`.
- **Authoritative Write State Publishing & RUB Session Recovery:**
  - Removed optimistic `publish_state()` calls prior to write confirmation in `BdrBleNumber`, `BdrBleSelect`, and `BdrBleText`; writes can now be queued during initial connection/snapshot and publish state only upon authoritative hardware readback.
  - Automatically re-authenticates the `RUB v2.01` session when a previously working datapoint returns `SDO_ABORT_UNSUPPORTED_ACCESS (0x06010000)` instead of permanently disabling the datapoint.
- **`GTW-IoT` Service 3 Skip, 2-Byte `Select` Writes, 6-Byte `TimeOfDay` & UTF-8 Safe Truncation:**
  - Skips Service 3 unlock immediately when Service 3 UUIDs are absent in GATT DB (e.g., `GTW-IoT`).
  - Serializes 1-byte or 2-byte Little-Endian enum payloads in `BdrBleSelect::control()` according to parameter wire size.
  - Decodes 6-byte CANopen CiA 301 `TIME_OF_DAY` (`ms_since_midnight` + `days_since_1984`) for `TimeOfDay` parameters (`0x3421..0x3423`).
  - Truncates `BdrBleText` writes on valid UTF-8 codepoint boundaries (`utf8_safe_truncate_len`) and fixes `NameError` in `obd.py:resolve_parameter()` on unknown hex indices.
  - Marked `parZoneFriendlyNameShort` (`0x3410`) as read-only (`"rw": false`) in `obd_catalog.json` and `docs/configurator.html` (with a backward-compatible warning in `text:`) since `EHC-08` treats `0x3410` as a read-only hardware terminal identifier (`CIRCA`/`CIRCB`).

---

## [1.4.0] - 2026-11-19

### Added
- **Writable String Platform (`text`):**
  - Added `components/bdr_ble/text/` platform (`esphome::text::Text`) for reading and editing writable `VisibleString` parameters in Home Assistant — including zone friendly names (`parZoneFriendlyName` / `0x340F`), short zone names (`parZoneFriendlyNameShort` / `0x3410`), user activity names (`parZoneFriendlyNameUserActivity` / `0x340D:01..06`), cooling setpoint names (`parZoneFriendlyNameCoolingSetpoint` / `0x3411:01..06`), appliance name (`parApApplianceName` / `0x3047`), and installer name/phone (`AP089` / `AP090`).
  - Added exact `len` character limits from `BDR_OBD.xml` to all 51 `VisibleString` entries in `obd_catalog.json` and automatically formats fixed-length null-padded (`0x00`) SDO `WriteConfirmedRequest` frames with automatic readback on `WRITE_POS_ACK`.
  - Updated `docs/configurator.html` to expose writable `VisibleString` parameters in the **Writable** tab with `text (rw)` / `text_sensor (ro)` selection, character limit badges (`max Nch`), and `text:` YAML generation.

### Fixed
- **ESPHome 2026.11 `EntityBase::get_name()` Deprecation Warning:**
  - Replaced deprecated `EntityBase::get_name()` calls in `mark_datapoint_unsupported_()` with a backward-compatible `get_log_name()` SFINAE helper, eliminating `-Wdeprecated-declarations` warnings on ESPHome `2026.11.0+`.

---

## [1.3.1] - 2026-11-19

### Added
- **Human-Readable SDO Abort Code Diagnostics (`sdo_abort_code_str`):**
  - Logs the exact 32-bit CANopen SDO abort code and description (e.g., `0x06020000: Object does not exist in object dictionary`, `0x06090011: Sub-index does not exist`, `0x06010000: Unsupported access to object (check auth_level)`) in `GetListResponse (0x09)`, `SingleReadNegAck (0x02)`, and `WriteNegAck (0x06)`.

### Fixed
- **`0x502E` Boolean Status Flag `0xFF` Normalization:**
  - Normalizes `0xFF` (`255`) raw values to `1` (`Yes` / `On`) for boolean enum status flags (such as `0x502E:01..07`) so `sensor`, `text_sensor`, and `binary_sensor` entities all report consistent states when supported by the appliance.

---

## [1.3.0] - 2026-11-18

### Added
- **7-Language Localization (`EN`, `DE`, `FR`, `NL`, `PL`, `IT`, `ES`):**
  - Added localized README files (`README.de.md`, `README.fr.md`, `README.nl.md`, `README.pl.md`, `README.it.md`, `README.es.md`).
  - Added external UI translation bundles (`docs/i18n/index_i18n.js` and `docs/i18n/configurator_ui_i18n.js`) and on-demand catalog translation dictionaries (`docs/i18n/{de,fr,nl,pl,it,es}.js`) covering all 3,092 datapoints, 233 Function Groups, and 204 Enum tables without increasing ESPHome firmware size.
  - Added a flag dropdown language selector to `docs/index.html` and `docs/configurator.html` with `localStorage` persistence and localized YAML `name:` generation.
- **Interactive Scrollspy & Collapsible Submenus (`docs/index.html`):**
  - Added real-time scrollspy highlighting for the sidebar Table of Contents and top navigation bar, automatically expanding subsection (`<h3>`) submenus for the active section.
- **Gateway Stale Bond Eviction & 60s Lockout Backoff:**
  - Automatically detects and clears stale local BLE bonds (`esp_ble_remove_bond_device`) when the boiler's `GTW-Blue` gateway evicts the oldest of its 3 pairing slots.
  - Added exponential pairing backoff (`90s → 180s → 300s → 600s`) that pauses `ble_client` reconnect attempts so the gateway's 60-second `Repeated Attempts (0x56)` lockout window can expire cleanly.

### Fixed
- **Multi-Fragment `GetListRequest (0x08)` TX Pacing & Automatic Single-Read Fallback:**
  - Fixed `DirectChannel` multi-fragment TX to pace 20-byte chunks (`1B seq + 19B payload`) via `ESP_GATTC_WRITE_CHAR_EVT` and start with the canonical `v2.00` header (`02 00 00 00 08 00 <count>`), enabling fast 16-item batch polling out of the box.
  - Any scalar datapoint returning `status != 0x01` inside a batch `GetListResponse (0x09)` now automatically falls back to individual `ReadRequest (0x00)` polling instead of being disabled.

---

## [1.2.0] - 2026-11-18

### Added
- **Binary Sensor Platform (`binary_sensor`):**
  - Added `components/bdr_ble/binary_sensor/` platform for polling boolean / two-state status signals (`OffOn`, `InactiveActive`, `YesNo`, etc., such as `HM012`, `HM013`, `AM015`, `HM008`, `DM000`) as `binary_sensor` entities (`0 = OFF`, `!= 0 = ON`).
  - Updated `docs/configurator.html` to default read-only boolean-enum signals to `binary_sensor` and generate `binary_sensor:` YAML blocks.
- **Snapshot Array Element Expansion & Breakdown (`docs/configurator.html`):**
  - Dynamically synthesizes rows for array sub-elements (`SubIndex >= 2`, such as `CP080 [2]..[6]`, `CP140 [2]..[6]`, `AP111 [2]`) reported in `BDR_SNAPSHOT:` logs and emits `sub_index:` in the generated YAML.
  - Displays an exact breakdown of configurable items vs. hidden composite `Struct` schedule tables in the snapshot status badge.

---

## [1.1.0] - 2026-11-18

### Added
- **Configurator Access Level Filter, View Tabs & `localStorage` Persistence (`docs/configurator.html`):**
  - Added `auth_level` (`L1 End User` .. `L4 Lab/OEM`) safety filter, row badges, and automatic minimum required `auth_level` calculation in the YAML generator.
  - Added segmented view tabs (`All Matching`, `Selected Only`, `Writable`, `Read-Only`) for easier selection review.
  - Added automatic `localStorage` state persistence across page reloads and a `Reset Defaults` button.
  - Enriched `obd_catalog.json` with `lvl` (`1..4`) metadata from `0x502B:01..15` and added `@<level>` tags to `BDR_SNAPSHOT:` log output.
- **GitHub Pages Documentation & `auth_level` Reference:**
  - Published the interactive ESPHome YAML Constructor and SEO-optimized documentation site on GitHub Pages (`https://d-lebed.github.io/esphome-bdr-ble/`).
  - Documented the 5 hardware access levels (`auth_level: 1..5`) and their mapping to `0x502B` (`SubIndex 1..15`).

---

## [1.0.0] - 2026-11-18

### Added
- **Parameter Writing Support (`number` & `select` platforms):**
  - Added `number` platform (`components/bdr_ble/number/`) for writable numeric parameters (`U8`, `I8`, `U16`, `I16`, `U32`, `I32`) with automatic unit/step/range inference and dynamic `min_value`/`max_value`/`step` updates from the boiler's `0x502B:01..05` menu descriptors.
  - Added `select` platform (`components/bdr_ble/select/`) for writable `Enum` parameters with compile-time option population from `obd_catalog.json`.
  - Implemented `WriteConfirmedRequest` (`Function = 0x04`) queue in `BdrBleComponent` with automatic read-back on `WritePosAck` (`Function = 0x05`) and state revert on `WriteNegAck` (`Function = 0x06`).
  - Updated `docs/configurator.html` to default writable `Parameter` datapoints to `number (rw)` / `select (rw)` and generate `number:` and `select:` YAML blocks.

### Changed
- **Modular C++ Architecture:**
  - Extracted pure protocol constants, CRC-16/MODBUS, 32-round TEA cipher, and datapoint encode/decode helpers into `bdr_protocol.h` and `bdr_protocol.cpp`.
  - Split `BdrBleComponent` into `bdr_ble.cpp` (lifecycle, BLE GATT/GAP state machine, TX framing, and polling/write scheduler) and `bdr_ble_parser.cpp` (RX notification reassembly, RUB authentication, `0x502B` snapshot discovery, `Auto-Skip`, and entity state dispatching).
  - Extracted `BdrBleNumber` and `BdrBleSelect` into dedicated platform submodules (`number/bdr_ble_number.h/.cpp` and `select/bdr_ble_select.h/.cpp`) using `Parented<BdrBleComponent>`.
  - Tracked `waiting_for_get_list_` separately from single-item reads/writes so a single write timeout never falsely downgrades `GetListRequest` batch polling.

### Fixed
- **State Machine, Transport & Write Hardening:**
  - Added timeout/retry handling for `STATE_SVC3_WAIT_RESULT` and `STATE_RUB_WAIT_AUTH_ACK`, plus `STATE_AUTH_FAILED` cooldown recovery and a consecutive-timeout session watchdog (`MAX_CONSECUTIVE_TIMEOUTS = 10`).
  - Added `InFlightType` request/response correlation (`IN_FLIGHT_SNAPSHOT`, `IN_FLIGHT_READ`, `IN_FLIGHT_WRITE`, `IN_FLIGHT_GET_LIST`) and state-guarded BLE notification handlers.
  - Hardened parameter writes: reject writes when not in `STATE_READY`, cap and clear `write_queue_` on disconnect, validate numeric range and sentinel bounds in `encode_numeric_datapoint()`, enforce `"rw": true` at compile time in `number:` and `select:`, and automatically read back parameter state if a write confirmation times out.
  - Added `HANDLE_SVC2_CH2` (`27`) Error Management notification handling (automatically re-unlocking on `[3, 0, 0, 4]` `"BLE services locked"`), RX segment sequence and staleness checks, SDO abort code filtering before `Auto-Skip`, and `OctetString` hex formatting for `text_sensor`.
- **CANopen Array Datapoint Default `SubIndex` (`IsArray="True"`):** Fixed default `sub_index` in `obd_catalog.json` and `docs/configurator.html` for all 916 `IsArray="True"` parameters and signals (such as `DP070`, `DP080`, `DP200`, `CP000`–`CP780`, `CM030`–`CM260`) from `0x00` (which in CANopen is the 1-byte array length header) to `0x01` (Zone 1 / Primary instance, matching the `0x502B` appliance descriptors).
- **Interactive YAML Constructor (`docs/configurator.html`):**
  - Display all `Enum` values and `FunctionGroup` badges in full without truncating after 5 items (`...`).
  - Improved responsive two-pane grid layout (`55% / 45%` on standard monitors, `52% / 48%` on wide monitors, and vertical stacking on narrow screens `< 1024px`) with `pre-wrap` YAML rendering so wide monitors no longer require horizontal scrolling in the YAML pane.

---

## [0.3.0] - 2026-11-18

### Added
- **Initial Release of `bdr_ble` ESPHome External Component:**
  - Full BLE client implementation for BDR Thermea appliances equipped with the **MK3 / EHC-08 / CU-GH08** Bluetooth Low Energy module (**De Dietrich Strateo / Alezio / Evodens / Naneo / Modulens / Kaliko**, **Baxi**, **Remeha**, **Brötje**, **Chappée**, **Oertli**).
  - Automatic BLE GAP Passkey Entry pairing (`pin:` configuration option in `bdr_ble:`) and two-stage 32-round TEA (`0x15EFA43F`) unlock handshake:
    - Stage 1: GATT Service 3 (`6a37b97e-779d-457f-8182-edf334edd01f`) Little-Endian TEA unlock using Bluedroid zero-length trigger write on handle `31`.
    - Stage 2: DirectChannel (`f8fc98e4-5919-4a5c-852e-dfe04ad383c0`) `RUB v2.01` Big-Endian TEA unlock (`auth_level: 4`).
  - Multi-segment `DirectChannel` TX/RX framing with reflected CRC-16/MODBUS (`init = 0xFFFF`, `poly = 0xA001`) verification and dynamic ATT MTU chunking.
- **Compile-Time CANopen Object Dictionary (`obd_catalog.json` & `obd.py`):**
  - Embedded catalog of **3,092 datapoints**, **204 enum tables**, **195 Function Groups (`FG0001..FGFFF0`)**, English labels (`BDR_OBD_Translations_en-GB`), and **14 controller board profiles** (`EHC-08`, `EHC-04`, `EHC-05`, `EHC-07/12/15`, `EHC-09/10/11`, `EHC-14/16`, `CU-08`, `CU-09`, `CU-15/16/17/21`, `CU-06/13/20/22`, `CU-OH01/02/04`, `CU-HW01`, `CU-EB`, `EEC-01/SCB`).
  - Resolve sensors by short menu code (`AM027`, `DM001`, `AC005`), OBD signal name (`varApTotalEnergyDelivery`), or hex index (`0x5044:00`) with automatic inference of `unit_of_measurement`, `accuracy_decimals`, `device_class`, `state_class`, `icon`, `scale`, and default `name`.
  - Zero firmware bloat: only the datapoints explicitly listed in YAML are compiled into the ESP32 binary.
- **Batch `GetListRequest (0x08)` Polling & Automatic Unsupported Datapoint Pruning (`Auto-Skip`):**
  - Automatically groups datapoints sharing the same `update_interval` into `GetListRequest` (`Function = 0x08`) batch requests (up to 16 items per batch).
  - Automatically disables polling (`Auto-Skip`) for any datapoint reported as unsupported by the boiler (`status != 0x01` in `GetListResponse` or `Function = 0x02` SDO Abort) with a one-time warning in the ESPHome log.
- **Dynamic Appliance Snapshot (`0x502B:01..15`) & Interactive HTML YAML Constructor (`docs/configurator.html`):**
  - Queries `0x502B:01..15` (`varApMenuDescriptor`) upon connection, parses 15-byte menu descriptors, and logs `BDR_SNAPSHOT:XXXX:YY,...` lines listing all parameters, signals, and counters physically active on the connected boiler.
  - Self-contained [`docs/configurator.html`](./docs/configurator.html) constructor with controller board model filter, `BDR_OBD` Function Group filter, live `BDR_SNAPSHOT:` log paste filter, subsystem/physical-type filters, and instant ESPHome YAML generation.
- **Comprehensive Protocol Specification (`docs/PROTOCOL_SPECIFICATION.md`):**
  - Complete documentation of the GATT table, TEA cipher variants, `DirectChannel` segmentation, `RUB v2.01` single and batch `GetList` framing, `0x502B` menu descriptor layout.

[Unreleased]: https://github.com/d-lebed/esphome-bdr-ble/compare/v2.0.0...HEAD
[2.0.0]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.9.2...v2.0.0
[1.9.2]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.9.1...v1.9.2
[1.9.1]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.9.0...v1.9.1
[1.9.0]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.8.0...v1.9.0
[1.8.0]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.7.0...v1.8.0
[1.7.0]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.6.0...v1.7.0
[1.6.0]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.5.1...v1.6.0
[1.5.1]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.5.0...v1.5.1
[1.5.0]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.4.0...v1.5.0
[1.4.0]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.3.1...v1.4.0
[1.3.1]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.3.0...v1.3.1
[1.3.0]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.2.0...v1.3.0
[1.2.0]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.1.0...v1.2.0
[1.1.0]: https://github.com/d-lebed/esphome-bdr-ble/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/d-lebed/esphome-bdr-ble/compare/v0.3.0...v1.0.0
[0.3.0]: https://github.com/d-lebed/esphome-bdr-ble/releases/tag/v0.3.0
