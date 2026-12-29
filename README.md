# Beko freezer → Home Assistant (ESPHome panel sniffer)

Read a **Beko freezer** display panel with an **ESP32** and add a **door contact** – the set temperature,
quick freeze, the warning LED and the door state appear in Home Assistant. Everything is local; the ESP only
**listens** to the panel cable, nothing is sent to the freezer and nothing has to be cut.

> ☕ **Like it? Support the project:** [ko-fi.com/honza26255](https://ko-fi.com/honza26255) ☕ – thank you!

**Tested on:** Beko **RFSA210K40WN** (upright freezer, touch panel with Set / Quick and a back-lit −18 … −24 °C indicator).
Other Beko freezers with the same panel (2× 74HC595, 6-wire cable) will very likely work.

![Tile states](docs/tile-states.png)

*(illustration of the dashboard tile states)*

## Why
This freezer has **no door switch** – the panel stays lit and it never beeps when the door is left open.
The ESP adds a door contact and reports what the panel shows. Together with any **smart plug with power
metering** you also see whether the compressor runs.

## What works
* **Set temperature** −18 / −20 / −22 / −24 °C (decoded from the panel LEDs)
* **Quick freeze** on / off
* **Warning** – the "!" LED (see [open question](docs/PROTOCOL.md#open-questions))
* **Door** open / closed – MC-38 reed contact
* **Key touched** – Set / Quick touch detected
* Diagnostics: raw LED byte, Wi-Fi signal, optional bus frame log for other models (`debug_frames: "true"`)
* **Dashboard tile** – outline blinks orange when the door is open, red for warning / no power, blue for quick freeze
* **Alert automation** example – door open, warning, no power, compressor not cooling / running non-stop

## Hardware
| Part | Note |
|---|---|
| ESP32 DevKit (ESP32-WROOM, e.g. USB-C CP2102) | powered from **its own USB charger** |
| 12× resistor 4.7 kΩ | four 5 V → 3.3 V dividers (or 1 kΩ + 2× 1 kΩ) |
| MC-38 reed contact | door |
| thin wires, heat-shrink | keep the panel wires short (≤ 30 cm) |
| smart plug with power metering (optional) | compressor monitoring |

## Wiring
![Wiring](docs/wiring.png)

| Panel pad | Wire | ESP32 |
|---|---|---|
| 1 | red 5 V | **not connected** |
| 2 | black GND | GND |
| 3 | green (keys) | divider → GPIO18 |
| 4 | brown (latch) | divider → GPIO19 |
| 5 | grey (data) | divider → GPIO21 |
| 6 | blue (clock) | divider → GPIO22 |
| MC-38 | – | GPIO23 + GND (no resistor) |

Each divider: **panel wire → 4.7 kΩ → GPIO**, and **GPIO → 4.7 kΩ → 4.7 kΩ → GND** (5 V × 2/3 ≈ 3.3 V).
Solder the wires to the **pads right below the connector** on the panel board – the connector stays untouched.

| Panel front | Connector pads | Board |
|---|---|---|
| ![](docs/panel-front.jpg) | ![](docs/panel-connector.jpg) | ![](docs/panel-board-ic1.jpg) |
| ![](docs/panel-indicator.jpg) *back-lit −18 indicator* |  | ![](docs/panel-board-ic2.jpg) |

**Before connecting the ESP32:** plug the panel back in and measure every divider point against GND –
nothing may be above 3.3 V (grey ≈ 2.8 V).

## Install
1. Copy `beko-freezer.yaml` and `beko_panel.h` into your ESPHome folder, add the keys from
   `secrets.example.yaml` to your `secrets.yaml`.
2. First flash over USB (ESPHome → Install → Plug into this computer, or web.esphome.io).
3. Add the device in Home Assistant (it is discovered automatically).
4. Dashboard: [dashboard/tile-card.yaml](dashboard/tile-card.yaml) – needs
   [button-card](https://github.com/custom-cards/button-card) (popup: browser_mod, optional).
   Rename `sensor.freezer_plug_power` / `switch.freezer_plug` to your smart plug.
5. Alerts: [examples/automation-alerts.yaml](examples/automation-alerts.yaml).

## Home Assistant entities
| Entity | Type | |
|---|---|---|
| Set temperature | sensor | −18 / −20 / −22 / −24 °C |
| Quick freeze | binary sensor | |
| Warning | binary sensor (problem) | "!" LED |
| Door | binary sensor (door) | MC-38 |
| Key touched | binary sensor | Set / Quick touched |
| Panel LED byte | text sensor (diagnostic) | raw byte, e.g. `FE` |
| WiFi signal, Status, Restart | diagnostic | |

## How it works
The main board shifts 16-bit frames into the two 74HC595 about 480× per second. Seven of eight frames only
scan the touch keys; in one frame the high byte switches the indicator LEDs. The ESP32 catches the clock and
latch edges in interrupts and takes the LED byte that is stable for 2 s. Details: [docs/PROTOCOL.md](docs/PROTOCOL.md).

## Troubleshooting
* **ESP not reachable after many quick power cycles** – ESPHome *safe mode* (only OTA port open):
  flash again over Wi-Fi, it boots normally afterwards.
* **Set temperature stays unknown** – check the clock / latch wires (blue → GPIO22, brown → GPIO19);
  enable `debug_frames: "true"` and look for frames `16:xxFE` in the log.
* **Door always open** – the magnet is too far from the contact (max ~1 cm gap).
* **Different model** – enable `debug_frames`, press Set and compare the frames with [PROTOCOL.md](docs/PROTOCOL.md).

## ⚠️ Safety & disclaimer
* The freezer runs on mains voltage. **Unplug it** before opening the panel or soldering; touch only the panel board
  (5 V), never the main board.
* Do **not** connect the panel red wire (5 V) to the ESP32 and never connect a 5 V signal without a divider.
* Opening the appliance may void the warranty. **You do this at your own risk.**
* Not affiliated with Beko / Arçelik; brand names are used only to describe compatibility.

## More projects by OLAF

* [krups-ea872-coffee-machine-esphome](https://github.com/Olaf-laboratory/krups-ea872-coffee-machine-esphome) – Krups EA872 coffee machine – panel bus control
* [aeg-dryer-macs-esphome](https://github.com/Olaf-laboratory/aeg-dryer-macs-esphome) – AEG condenser dryer – MACS bus read-only
* [bosch-oven-dbus-esphome](https://github.com/Olaf-laboratory/bosch-oven-dbus-esphome) – Bosch Serie 8 oven without Home Connect – BSH D-Bus 2 decoded
* [samsung-washer-ww90ta-esphome](https://github.com/Olaf-laboratory/samsung-washer-ww90ta-esphome) – Samsung WW90TA washer – panel line sniffer
* [acer-projector-rs232-esphome](https://github.com/Olaf-laboratory/acer-projector-rs232-esphome) – Acer projector – RS232 control & lamp hours
* [viessmann-vitodens-opentherm-esphome](https://github.com/Olaf-laboratory/viessmann-vitodens-opentherm-esphome) – Viessmann Vitodens 111-W boiler – OpenTherm control (DIYLESS shield)
* [gas-meter-pulse-counter-esphome](https://github.com/Olaf-laboratory/gas-meter-pulse-counter-esphome) – Gas meter pulse counter, reading stored in flash
* [grundfos-upm3-pwm-monitor-esphome](https://github.com/Olaf-laboratory/grundfos-upm3-pwm-monitor-esphome) – Grundfos UPM3 circulation pump monitor (PWM feedback)
* [tigo-taptap-usr-dr134-home-assistant](https://github.com/Olaf-laboratory/tigo-taptap-usr-dr134-home-assistant) – Tigo optimizers read locally – USR-DR134 + TapTap
* [wattrouter-eco-usb-reader](https://github.com/Olaf-laboratory/wattrouter-eco-usb-reader) – WATTrouter ECO – USB read-only reader
* [electricity-meter-dlms-esphome](https://github.com/Olaf-laboratory/electricity-meter-dlms-esphome) – Smart electricity meter EG.D (DLMS RS485, RJ-12)
* [tapo-c200-unbrick-uart-recovery](https://github.com/Olaf-laboratory/tapo-c200-unbrick-uart-recovery) – Tapo C200 v1 unbrick – UART console + hidden Ethernet recovery
* [solax-ev-charger-solar-home-assistant](https://github.com/Olaf-laboratory/solax-ev-charger-solar-home-assistant) – SolaX X3-HAC EV charger – smart solar & off-peak charging (blueprints)
* [home-assistant-voice-pe-custom-wake-word](https://github.com/Olaf-laboratory/home-assistant-voice-pe-custom-wake-word) – Voice PE – train your own wake word (Home Assistant add-on)

## Author

**OLAF** – ☕ [ko-fi.com/honza26255](https://ko-fi.com/honza26255)

## License

MIT – see [LICENSE](LICENSE).
