# Компонент BLE ESPHome для котлов и тепловых насосов BDR Thermea / De Dietrich / Baxi / Remeha (`bdr_ble`)

[![Documentation](https://img.shields.io/badge/docs-GitHub%20Pages-38bdf8?style=flat-square)](https://d-lebed.github.io/esphome-bdr-ble/?lang=ru)
[![Interactive YAML Configurator](https://img.shields.io/badge/configurator-Interactive%20YAML%20Builder-22c55e?style=flat-square)](https://d-lebed.github.io/esphome-bdr-ble/configurator.html?lang=ru)
[![Release](https://img.shields.io/github/v/release/d-lebed/esphome-bdr-ble?style=flat-square)](https://github.com/d-lebed/esphome-bdr-ble/releases)
[![License](https://img.shields.io/badge/license-Apache%202.0-blue?style=flat-square)](./LICENSE)
[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20Me%20a%20Coffee-support-FFDD00?style=flat-square&logo=buy-me-a-coffee&logoColor=black)](https://buymeacoffee.com/lebiadz)

🌐 **Язык:** [English](./README.md) | [Deutsch](./README.de.md) | [Français](./README.fr.md) | [Nederlands](./README.nl.md) | [Polski](./README.pl.md) | [Italiano](./README.it.md) | [Español](./README.es.md) | **Русский**

**Внешний компонент ESPHome (`bdr_ble`)** для мониторинга и управления тепловыми насосами, конденсационными котлами и водонагревателями группы **BDR Thermea** (**De Dietrich**, **Baxi**, **Remeha**, **Brötje**, **Chappée**, **Oertli**) в **Home Assistant** по **Bluetooth Low Energy (BLE)**.

Общается напрямую со встроенным **интерфейсом Bluetooth MK3 / EHC-08 / CU-GH08** оборудования (тем же интерфейсом BLE, который используют официальные сервисные приложения *De Dietrich PRO*, *Baxi Service Tool* и *Remeha Smart Service*) с помощью любой стандартной платы **ESP32** (`ESP32`, `ESP32-S3`, `ESP32-C3`, `ESP32-C6`) — **без покупки проприетарного шлюза `GTW-08` и без прокладки проводов**, оставляя существующий комнатный термостат **OpenTherm / R-Bus** полностью нетронутым.

---

## 📖 Документация и интерактивный YAML-конфигуратор

- **📘 [Полная документация и руководство по настройке (GitHub Pages — Русский)](https://d-lebed.github.io/esphome-bdr-ble/?lang=ru)**
  - [Поддерживаемые котлы и тепловые насосы (`EHC-*`, `CU-*`, `SCB-*`)](https://d-lebed.github.io/esphome-bdr-ble/?lang=ru#compatibility)
  - [Требования и сопряжение по BLE](https://d-lebed.github.io/esphome-bdr-ble/?lang=ru#requirements)
  - [Поиск поддерживаемых датчиков за 3 шага (`BDR_SNAPSHOT`)](https://d-lebed.github.io/esphome-bdr-ble/?lang=ru#discovery-workflow)
  - [Справочник конфигурации (`sensor`, `binary_sensor`, `text_sensor`, `number`, `select`, `text`, `datetime`, `button`)](https://d-lebed.github.io/esphome-bdr-ble/?lang=ru#configuration)
  - [FAQ и устранение неполадок](https://d-lebed.github.io/esphome-bdr-ble/?lang=ru#faq)
- **⚡ [Интерактивный YAML-конфигуратор ESPHome (с русскими названиями параметров)](https://d-lebed.github.io/esphome-bdr-ble/configurator.html?lang=ru)**
  - Просматривайте все **3 092 точки данных OBD BDR Thermea**, фильтруйте по модели платы контроллера (`EHC-08`, `CU-08` и др.) или вставьте ваш лог `BDR_SNAPSHOT:` из ESPHome для генерации готового YAML.
- **🔬 [Спецификация протокола BLE BDR Thermea / De Dietrich (English)](./docs/PROTOCOL_SPECIFICATION.md)**
- **📋 [История изменений (Changelog)](./CHANGELOG.md)**

---

## Основные возможности

- **100 % беспроводное подключение по BLE:** физические клеммы `R-Bus` / `OpenTherm` / `L-Bus` остаются полностью свободными.
- **Динамическое определение GATT UUID, сопряжение с PIN-кодом и поддержка `GTW-IoT`:**
  - Динамически определяет все дескрипторы (handles) характеристик GATT и CCCD по 128-битным UUID при подключении (работает на платах `EHC-08`, `EHC-16`, `CU-*`, `GTW-22` и `GTW-IoT`).
  - Поддерживает как **встроенный BLE (`MK3` / `GTW-22`) с 6-значным PIN-кодом**, так и **внешние хабы `GTW-IoT` без PIN-кода** (достаточно опустить `pin:` в YAML и нажать кнопку на хабе).
  - Автоматически восстанавливается при устаревших ключах сопряжения (когда 4-е сопряжённое устройство вытесняет самое старое из 3 слотов шлюза) и учитывает 60-секундную блокировку шлюза (отсрочка `90s → 180s → 300s → 600s`).
  - Настраиваемый аппаратный уровень доступа (`auth_level: 1..4`: `1` = Пользователь, `2` = Монтажник стандарт, `3` = Сервис, `4` = Лаборатория/OEM).
- **Чтение и запись параметров:**
  - `sensor`, `binary_sensor` и `text_sensor`: чтение температур, давления воды, флагов состояния (`HM012`, `HM013`, `AM015`), перечислений статусов, строк и счётчиков потреблённой/выработанной энергии (кВт·ч).
  - `number`, `select`, `text` и `datetime`: изменение числовых уставок (например, комфортная/эко температура ГВС, уставки подачи), режимов работы (перечисления), текстовых меток (названия зон `parZoneFriendlyName`, названия пользовательских режимов `parZoneFriendlyNameUserActivity`, контакты монтажника `AP089`/`AP090`) и временных меток CiA 301 `TimeOfDay` (`parZoneStartTimeHoliday`, `parZoneEndTimeHoliday`, `DP170`, `DP180`, `0x3423:01`, `AP050` через встроенный выбор даты/времени в Home Assistant + действие `bdr_ble.clear_datetime`) через `WriteConfirmedRequest 0x04` с автоматическим чтением аппаратных пределов из `0x502B` (через согласование V2 `0x502C` → `0x502D`), сохранением в NVS-флеш ESP32 (можно отключить для отдельной сущности через `device_limits: false`) и локальной проверкой допустимого диапазона перед отправкой.
- **Поиск узлов CAN и снимка `0x502B` по запросу (`button` и `bdr_ble.discover`):**
  - При первой загрузке тихо считывает аппаратные пределы `0x502B` только для настроенных CAN-узлов (последующие переподключения BLE сразу переходят к опросу без спама в логах).
  - Нажатие кнопки `button: platform: bdr_ble` (или вызов действия автоматизации `bdr_ble.discover`) сканирует активные узлы CAN (`0x1F85:00` + `0x2001:02`) и выводит в лог строки `BDR_SNAPSHOT:` / `BDR_SNAPSHOT[N<id>]:` для каждой обнаруженной платы.
- **Без раздувания прошивки и высокоскоростной пакетный опрос:** преобразует коды меню (`AM027`, `DM001`, `AC005`, `DP070`) на этапе компиляции, объединяет запросы в пакеты `GetListRequest (0x08)` и автоматически пропускает неподдерживаемые точки данных (`Auto-Skip`).

---

## Аппаратная совместимость (проверено vs. теоретически)

- **✅ Физически проверено и подтверждено:**
  - **De Dietrich Strateo R32** (плата контроллера `EHC-08`, встроенный BLE `01.00` с 6-значным PIN-кодом, протокол RUB `02.01`).
  - **Remeha Elga Ace All-in-One** (гибридный тепловой насос/котёл `EHC-15` через внешний хаб **Remeha Home Hub `GTW-IoT`** без PIN-кода).
- **⚠️ Теоретическая / непроверенная совместимость (общая платформа MK3 BLE / CAN-IP):**
  - Другие устройства BDR Thermea, оснащённые **модулем MK3 HMI / BLE** или **GTW-IoT** (`EHC-04`, `EHC-05`, `EHC-07`, `EHC-09`, `EHC-14`, `EHC-16`, `CU-08` / `CU-GH08`, `CU-09`, `CU-16`, `CU-13`, `CU-OH02`, `CU-HW01`, `CU-EB`, `EEC-01 / SCB-*` марок **De Dietrich**, **Baxi**, **Remeha**, **Brötje**, **Chappée** и **Oertli**), используют тот же BLE GATT-сервис и словарь `obd_catalog.json` в официальном сервисном приложении, но **НЕ проверялись автором на реальном оборудовании**.

👉 См. **[Таблицу аппаратной совместимости в документации](https://d-lebed.github.io/esphome-bdr-ble/?lang=ru#compatibility)**.

---

## Быстрый старт

См. [`example.yaml`](./example.yaml) и **[Полную документацию](https://d-lebed.github.io/esphome-bdr-ble/?lang=ru#quick-start)** для подробных инструкций:

```yaml
external_components:
  - source: github://d-lebed/esphome-bdr-ble@v1.7.0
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
  pin: !secret strateo_ble_pin  # Удалите 'pin:' для внешних хабов GTW-IoT (без PIN); PIN, начинающийся с нуля ("012345"), берите в кавычки в secrets.yaml
  node_id: 1
  auth_level: 4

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

## Отказ от ответственности и ограничение ответственности

Этот проект является **независимым неофициальным исследованием протокола**, созданным исключительно в образовательных целях и для обеспечения совместимости отопительного оборудования **BDR Thermea Group** с **Home Assistant** / **ESPHome**.

- **Проверено на ограниченном числе моделей:** физическое тестирование автором проводилось на собственном тепловом насосе **De Dietrich Strateo R32 (`EHC-08`)**, а также подтверждено сообществом на **Remeha Elga Ace All-in-One (`EHC-15` + `GTW-IoT`)**. Остальные модели из каталога не тестировались.
- **Риск потери гарантии:** подключение стороннего ПО/оборудования или аутентификация с сервисным уровнем доступа (`auth_level: 4`) может фиксироваться контроллером устройства и **может привести к аннулированию гарантии производителя или монтажника**.
- **Риск при записи параметров:** запись параметров (`number:` / `select:` / `text:` / `datetime:`) изменяет внутренние настройки контроллера в энергонезависимой памяти (EEPROM/Flash). Некорректные значения или частая запись параметров из автоматизаций могут ускорить износ памяти контроллера или вызвать небезопасную работу системы отопления.
- **Без гарантий и ответственности:** данное ПО предоставляется **«КАК ЕСТЬ»** («AS IS»), без каких-либо явных или подразумеваемых гарантий. **Ни при каких обстоятельствах автор или участники проекта не несут ответственности за любые прямые, косвенные, случайные или последующие убытки** (включая повреждение оборудования, протечки/замерзание, травмы, потерю отопления или ГВС, либо утрату гарантии производителя), возникшие в результате использования этого ПО. **Вы используете это ПО полностью на свой страх и риск.**
- **Отсутствие аффилированности и товарные знаки:** проект не связан с **BDR Thermea Group B.V.**, **De Dietrich Thermique**, **Baxi**, **Remeha**, **August Brötje GmbH**, **Chappée** или **Oertli** и не поддерживается ими. Все названия брендов и продуктов являются товарными знаками соответствующих владельцев и используются исключительно в описательных целях (*номинативное добросовестное использование*).
- **Право на совместимость и лицензия:** опубликовано в соответствии с **Директивой ЕС 2009/24/EC**, **статьёй 75 Закона Польши об авторском праве** и **решением Суда ЕС по делу C-406/10**. Оригинальный исходный код распространяется по лицензии [Apache License 2.0](./LICENSE).
