# 🎯 Quiz Buttons (ESP-IDF + ESP-NOW)

[![ESP-IDF](https://img.shields.io/badge/Framework-ESP--IDF-E7352C?style=for-the-badge&logo=espressif&logoColor=white)](https://docs.espressif.com/projects/esp-idf/)
[![MCU](https://img.shields.io/badge/MCU-ESP32-000000?style=for-the-badge&logo=c&logoColor=white)](https://www.espressif.com/)
[![Protocol](https://img.shields.io/badge/Transport-ESP--NOW-00979D?style=for-the-badge&logo=wifi&logoColor=white)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/network/esp_now.html)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg?style=for-the-badge)](https://www.gnu.org/licenses/gpl-3.0)

A wireless quiz buzzer system built on two **ESP32** boards communicating via **ESP-NOW**. Whichever player presses their button first triggers their LED strip/light for the round duration and activates an audible alarm for 1 second, while locking out the opponent's button.

---

## ✨ Features

* ⚡ **Ultra-Low Latency:** Direct peer-to-peer communication over `ESP-NOW` with no Wi-Fi router required.
* 🔁 **Unified Firmware:** Flash the exact same binary onto both boards—each ESP32 reads its factory eFuse MAC address at boot and automatically identifies itself as `NODE_A` or `NODE_B`.
* 💡 **Winner Indication & Lockout:** Lights stay on for the full lockout period (`LOCK_DURATION_MS`), while the buzzer/alarm on `GPIO4` pulses for `1` second (`ALARM_DURATION_MS`).
* 🛡️ **Sender Filtering:** Incoming ESP-NOW packets are verified against the paired peer's MAC address.
* ⚙️ **Centralized Configuration:** All GPIO assignments, MAC addresses, and timing constants live in `main/hardware_config.h`.

---

## 🔌 Wiring & Schematic

<p align="center">
  <img src="docs/schematic.png" alt="Quiz Button Node Wiring Diagram" width="750" />
</p>


> 💡 Place your wiring diagram image at `docs/schematic.png` (or update the `src` path above to match your file).

### Pinout (`main/hardware_config.h`)

| Function                         | ESP32 Pin | Notes                                                        |
| :------------------------------- | :-------: | :----------------------------------------------------------- |
| 🔘 Player Button (`BUTTON_GPIO`)  | `GPIO33`  | Configured with internal pull-up (`GPIO_PULLUP_ENABLE`), active `LOW` (connect button between `GPIO33` and `GND`) |
| 💡 LED / Light Strip (`LED_GPIO`) | `GPIO19`  | Digital output (`HIGH` when active)                          |
| 🔊 Alarm / Buzzer (`ALARM_GPIO`)  |  `GPIO4`  | Digital output (`HIGH` for `1000 ms` on win)                 |

### Timing Parameters

| Constant                      |  Default   | Description                                                 |
| :---------------------------- | :--------: | :---------------------------------------------------------- |
| `LOCK_DURATION_MS`            | `5000 ms`  | Round lockout and winner light duration                     |
| `ALARM_DURATION_MS`           | `1000 ms`  | Sound/alarm pulse duration when triggered                   |
| `DEBOUNCE_DELAY_MS`           |  `20 ms`   | Mechanical switch debounce interval                         |
| `INITIAL_EVAL_DELAY_MS`       |  `30 ms`   | Initial contention window after pressing                    |
| `RAND_EVAL_MIN_MS` / `MAX_MS` | `15–80 ms` | Randomized tie-breaker window for near-simultaneous presses |

---

## 📡 How the Protocol Works

1. When a player presses their button, the node sends a `'P'` (*Pressed*) packet to the peer and enters a brief contention window (`INITIAL_EVAL_DELAY_MS`).
2. If the peer has not pressed its button, it immediately locks itself out (`locked = true`).
3. If both players press nearly simultaneously, both nodes randomize their evaluation timeout (`15–80 ms`) to break the tie.
4. Once a node's evaluation timer expires without receiving a lock command, it declares victory, turns on `LED_GPIO` and `ALARM_GPIO`, and broadcasts `'L'` (*Lock*) to the opponent.

---

## 📁 Project Structure

```text
├── CMakeLists.txt
├── sdkconfig
├── docs/
│   └── schematic.png          # Hardware wiring diagram
└── main/
    ├── CMakeLists.txt
    ├── hardware_config.h      # Pins, MAC addresses, and timing settings
    └── main.c                 # Button handling, timers, and ESP-NOW logic
```

---

## 🛠️ Setup & Flashing (VS Code + ESP-IDF)

1. **Set both board MAC addresses** in `main/hardware_config.h`:

   ```c
   #define NODE_A_MAC_ADDR     { 0xC8, 0xF0, 0x9E, 0x4D, 0x4B, 0x4C }
   #define NODE_B_MAC_ADDR     { 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF }
   ```

   > 💡 Don't know a board's MAC address yet? Flash the firmware and check the serial monitor at boot—it prints `Self MAC: xx:xx:xx:xx:xx:xx`.

2. **Select the target and serial port** in the VS Code ESP-IDF extension (`esp32` and your COM/tty port).

3. **Build and flash** both boards using **ESP-IDF: Build, Flash and Start a Monitor on Your Device**.

---

## 📄 License

This project is licensed under the **GNU General Public License v3.0 (GPLv3)**. See the [LICENSE](LICENSE) file for details.
