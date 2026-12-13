# Smart Soil Moisture & Automated Irrigation System 
(ESP32 + Blynk + Open-Meteo)

An IoT-based precision irrigation prototype built with an **ESP32**, **Soil Moisture Sensor**, **5V Relay Module**, and **Blynk Cloud**. The system monitors real-time soil moisture, automates watering using hysteresis thresholds, and integrates live 3-hour precipitation forecasts from the **Open-Meteo API** to skip unnecessary irrigation when rain is expected.

---

## Components Required

| Components | Specification |
| :--- | :--- |
| **ESP32 Development Board** | Main microcontroller & Wi-Fi gateway (3.3V logic) |
| **Soil Moisture Sensor** | Analog capacitive/resistive sensor (`AO` output) |
| **5V Single-Channel Relay Module** | Electromechanical switch isolating control logic from pump power |
| **Mini DC Submersible Water Pump** | 3V–6V DC pump for automated irrigation |
| **4x AA Battery Pack** | Dedicated external power supply (~6V DC) for the water pump |
| **Jumper Wires & USB Type-C Cable** | Circuit connections and ESP32 power/programming |

---

## Hardware Connections

The circuit is split into two electrically isolated loops—a **3.3V sensing/control loop** on the ESP32 and a **6V actuator loop** for the water pump—to prevent motor back-EMF spikes and brownout resets.

### 1. Soil Moisture Sensor & ESP32
| Sensor Pin | ESP32 Pin | Purpose |
| :--- | :--- | :--- |
| `VCC` | `3V3` | 3.3V power supply |
| `GND` | `GND` | Common signal ground |
| `AO` | `GPIO 34` | Analog moisture reading (ADC1 input-only pin) |

### 2. Relay Module (Control Side) & ESP32
| Relay Pin | ESP32 Pin | Purpose |
| :--- | :--- | :--- |
| `VCC` | `3V3` (or `VIN`) | Relay module power |
| `GND` | `GND` | Common signal ground |
| `IN` | `GPIO 26` | Active-LOW / floating trigger control |

### 3. Water Pump & Battery Pack & Relay (Load Side)
* **Battery Pack Positive (`+`)** -> Relay `COM` (Common terminal)
* **Water Pump Positive (`+`)** -> Relay `NO` (Normally Open terminal)
* **Battery Pack Negative (`-`)** -> Connected directly to **Water Pump Negative (`-`)** *(kept isolated from ESP32 `GND`)*

---

## Software & Firmware

The complete ESP32 Arduino sketch is located in the **[`Soil Moisture Monitor`](./Soil%20Moisture%20Monitor)** folder in this repository.

### Software Stack & Libraries
* **Firmware IDE:** Arduino IDE (with the **ESP32 Board Package** installed)
* **IoT Cloud Platform:** **Blynk IoT** (`BlynkSimpleEsp32.h`) for live telemetry, status tracking, and remote demo overrides
* **Weather Data Source:** **Open-Meteo REST API** (`HTTPClient.h`) — fetches live 3-hour precipitation probability for Bengaluru (`12.9716° N, 77.5946° E`) over HTTP with zero external JSON libraries or API keys required
* **Built-in ESP32 System Headers:** `WiFi.h`, `soc/soc.h`, and `soc/rtc_cntl_reg.h` (for brownout stability during Wi-Fi startup)

### Key Firmware Modules
* **`getSmoothedMoisture()`:** Samples `GPIO 34` ten times per cycle and averages the 12-bit ADC readings (`0–4095` mapped to `0%–100%`) to filter out transient noise spikes.
* **`fetchRainForecast()`:** Queries Open-Meteo every 15 minutes and parses the peak 3-hour precipitation probability directly from the HTTP response.
* **`checkSoilAndWater()`:** Evaluates the 60% rain-skip override first, then applies hysteresis control (`< 30%` ON, `>= 70%` OFF) so the relay switches cleanly without chatter.
* **`setPump()`:** Drives `GPIO 26` `LOW` to turn the relay ON and switches `GPIO 26` to high-impedance `INPUT` mode to turn it OFF cleanly without 3.3V-to-5V voltage leakage.
* **Non-Blocking Cloud Sync (`Blynk.config()` & `BlynkTimer`):** Keeps local moisture sensing and pump shutoff running in real time even if Wi-Fi reconnects.

## How It Works

1. **Noise-Filtered Soil Sensing:** Every 1 second, the ESP32 samples `GPIO 34` ten times, averages the raw 12-bit ADC readings (`0–4095`), and maps them to a `0%–100%` moisture scale to eliminate sudden analog dips.
2. **Live Weather Forecast Integration:** Every 15 minutes (and shortly after boot), the ESP32 sends an HTTP `GET` request to the **Open-Meteo API** (`api.open-meteo.com`) for Bengaluru (`12.9716° N, 77.5946° E`) and extracts the peak precipitation probability over the next 3 hours without requiring an API key or external JSON parser library.
3. **Rain-Skip & Hysteresis Control:**

   * **Rain Override:** If the 3-hour precipitation probability is **$\ge 60\%$** (or the Blynk Demo Rain switch `V4` is toggled ON), the pump stays OFF (`Skipped: Rain Expected`) to conserve water.
   * **Hysteresis Watering:** When rain probability is **$< 60\%$**, the pump turns **ON** when soil moisture drops **below

## Project showcase

### Working Prototype

https://github.com/user-attachments/assets/b7c3eb39-462a-4f93-a159-725ff297246b


### The setup

<img width="693" height="1232" alt="soil moisture setup" src="https://github.com/user-attachments/assets/5656f64d-846f-42c9-879d-3319158c2d70" />
<img width="1135" height="935" alt="soil moisture hardware" src="https://github.com/user-attachments/assets/f3d3f76b-2984-44eb-865e-eb0a7ba3d71d" />

