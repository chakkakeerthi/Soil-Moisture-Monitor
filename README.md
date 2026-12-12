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

## How It Works

1. **Noise-Filtered Soil Sensing:** Every 1 second, the ESP32 samples `GPIO 34` ten times, averages the raw 12-bit ADC readings (`0–4095`), and maps them to a `0%–100%` moisture scale to eliminate sudden analog dips.
2. **Live Weather Forecast Integration:** Every 15 minutes (and shortly after boot), the ESP32 sends an HTTP `GET` request to the **Open-Meteo API** (`api.open-meteo.com`) for Bengaluru (`12.9716° N, 77.5946° E`) and extracts the peak precipitation probability over the next 3 hours without requiring an API key or external JSON parser library.
3. **Rain-Skip & Hysteresis Control:**
   * **Rain Override:** If the 3-hour precipitation probability is **$\ge 60\%$** (or the Blynk Demo Rain switch `V4` is toggled ON), the pump stays OFF (`Skipped: Rain Expected`) to conserve water.
   * **Hysteresis Watering:** When rain probability is **$< 60\%$**, the pump turns **ON** when soil moisture drops **below
