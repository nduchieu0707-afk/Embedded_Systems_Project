# [Embedded Systems] – Smart Multi-Crop Grow Controller (Raspberry Pi Pico W)

![Platform](https://img.shields.io/badge/Platform-Raspberry%20Pi%20Pico%20W-red)
![Language](https://img.shields.io/badge/Language-C++%20%7C%20JavaScript-blue)
![Backend](https://img.shields.io/badge/Backend-Node.js%20%7C%20Express-green)
![Protocol](https://img.shields.io/badge/Protocol-HTTP%20%7C%20WebSocket-orange)

|||

**VIDEO LINKS TO FULL OPERATIONAL DEMONSTRATION**: https://www.youtube.com/watch?v=3HhMnnCQGWs

## 1. Our Idea

A **Smart Multi-Crop Grow Controller** using **Raspberry Pi Pico W**.

The system monitors **soil moisture**, **water levels (flood/rain)**, and **ambient temperature/humidity** using sensors. If the soil is dry, it automatically triggers an **LED** (which can be replaced by a **water pump**). If flooding is detected indoors, it sounds an alarm and cuts power to the pump.

Unlike basic IoT projects that use third-party apps, this project features a **custom-built Web Dashboard** (Node.js + HTML/JS). Real-time telemetry (moisture, temperature, humidity, pump status, environment mode) is transmitted to the web dashboard over **Wi-Fi via HTTP and WebSockets (Socket.IO)**, allowing seamless control and monitoring from any phone or PC on the same network.

|||

## 2. Project Structure

### Flow

1. **Initialize:** When powered on, the Pico W sets up GPIO pins, configures sensors, connects to Wi-Fi, and establishes a connection with the Node.js server.
2. **Fetch Configuration:** Every 5 seconds, the Pico W asks the server which crop profile (Leafy, Root, Mushroom, Fruit) and environment mode (Indoor, Outdoor) the user selected on the Web UI.
3. **Read Sensors:** The system continuously reads soil moisture (ADC), water level (ADC), and DHT22 temperature/humidity every 2 seconds.
4. **Control Logic:** 
   - If soil is dry (Raw > 3000), it turns ON the pump (LED).
   - If flood is detected indoors, it turns OFF the pump and activates the buzzer.
   - If rain is detected outdoors, it pauses the pump.
5. **Wireless Transmission:** Current telemetry is sent via **HTTP POST** to the Node.js server every 3 seconds. The server instantly pushes this data to the Web Dashboard using **Socket.IO**.

```mermaid
flowchart TD
    A[Power ON] --> B[Initialize pins, sensors, Wi-Fi]
    B --> C[Fetch Config from Server]
    C --> D[Read soil, water, DHT22]
    D --> E{Environment Mode?}
    E -- Indoor & Flooded --> F[Pump OFF + Buzzer ON]
    E -- Outdoor & Raining --> G[Pump OFF + Buzzer OFF]
    E -- Dry Soil --> H[Pump ON + Buzzer OFF]
    E -- Optimal --> I[Pump OFF + Buzzer OFF]
    F --> J[Send JSON via HTTP POST]
    G --> J
    H --> J
    I --> J
    J --> K[Node.js Server -> Web Dashboard]
    K --> C
```

### Hardware Structure

- **MCU (Main Brain):** Raspberry Pi Pico W (handles logic, ADC reading, and Wi-Fi transmission).
- **Inputs (Sensors):**
  - **Soil Moisture Sensor:** Measures soil wetness (Analog ADC, GP26).
  - **Water Level Sensor:** Detects flooding or rain (Analog ADC, GP27).
  - **DHT22 Sensor:** Measures air temperature and humidity (Digital, GP15).
- **Outputs (Actuators & Display):**
  - **LED:** Simulates the water pump (ON = watering, GP14).
  - **Active Buzzer:** Audio alert for flooding or critical dry conditions (GP13).
- **Connectivity:** Wi-Fi telemetry to a local Node.js server via HTTP and WebSockets.
- **Future work:** Replace the LED with a 5V relay + DC water pump with **no change to the core control logic**.

### Block Diagram

```text
 +----------------------+                          +------------------------+
 |  Soil Moisture Sensor|--- analog (ADC) -------->|                        |--> LED (simulated pump)
 +----------------------+                          |                        |
                                                   |    Raspberry Pi        |--> Active Buzzer (alerts)
 +----------------------+                          |       Pico W           |
 |  Water Level Sensor  |--- analog (ADC) -------->|      (C++/Arduino)     |
 +----------------------+                          |                        |
                                                   +-----------+------------+
 +----------------------+                                      |
 |  DHT22 (Temp/Humid.) |--- digital (GPIO) -------------------+
 +----------------------+                                      |
                                                               | Wi-Fi (HTTP POST/GET)
                                                               v
                                                   +------------------------+
                                                   |  Node.js Server        |
                                                   |  (Express + Socket.IO) |
                                                   |  SQLite Database       |
                                                   +-----------+------------+
                                                               |
                                                               | WebSockets
                                                               v
                                                   +------------------------+
                                                   |  Custom Web Dashboard  |
                                                   |  (PC / Mobile Browser) |
                                                   +------------------------+

 Future: LED  ==>  5V Relay Module  ==>  DC Water Pump
```

---

## 3. Software Structure (How the files work)

The project is divided into 3 main components:

1. **`The_Hardware.ino` (Pico W Firmware - C++):**
   - Reads analog/digital data from sensors.
   - Executes the local control logic (turns LED/Buzzer on/off based on thresholds).
   - Periodically fetches configuration from the server (`GET /api/config`).
   - Sends sensor telemetry to the server every 3 seconds (`POST /api/data`).
2. **`server.js` (Node.js Backend - JavaScript):**
   - Acts as the central hub. Receives data from the Pico W and stores it in an SQLite database.
   - Broadcasts the data in real-time to the Web Dashboard using Socket.IO (`io.emit`).
   - Provides API endpoints for the Web UI to change the Crop Profile and Environment Mode.
3. **`index.html` (Web Dashboard - HTML/JS):**
   - Listens for Socket.IO events to update the UI instantly without refreshing.
   - Displays live sensor data and visual alerts (e.g., "FLOODING DETECTED!").
   - Sends fetch requests to the server when the user applies new settings.

---

## 4. User Interface (Web Dashboard)

The user interface is a custom, responsive web application built with HTML/CSS/JS. 

- **Control Panel:** Dropdown menus to select Crop Profiles and Environment Modes. Sends `POST` requests to the server.
- **Real-time Data:** Displays live Temperature, Humidity, Soil status (WET/DRY), and Pump status (ON/OFF).
- **Alert System:** Blinking red text for "FLOODING DETECTED!" or green text for "Raining - Paused watering".

*Figure: Web Dashboard Mockup*

```text
+---------------------------------+  +---------------------------------+
|            Control              |  |        Real-time Data           |
+---------------------------------+  +---------------------------------+
| Select crop type:               |  |  Temp: 28.5 °C                  |
| [ Leafy Vegetables (LEAFY) v ]  |  |  Hum: 60 %                      |
| [ Apply ]                       |  |  Soil: 2559 (WET)               |
|                                 |  |  Pump: OFF                      |
| Growing environment:            |  |                                 |
| [ Indoor (Anti-flooding)   v ]  |  |  No water detected              |
| [ Apply ]                       |  |                                 |
+---------------------------------+  +---------------------------------+
```

---

## 5. Installation & Setup

### A. Hardware Setup (Pico W)
1. Open `The_Hardware.ino` in **Arduino IDE**.
2. Install the `DHT sensor library` via Library Manager.
3. Update your Wi-Fi credentials and the Server IP address in the code:
   ```cpp
   const char* ssid = "YOUR_WIFI_NAME";
   const char* password = "YOUR_WIFI_PASSWORD";
   const String serverUrl = "http://192.168.1.X:3636"; // Your PC's IP
   ```
4. Flash the code to the Pico W. Open the Serial Monitor (115200 baud) to verify connection.

### B. Software Setup (Server & Web)
1. Ensure **Node.js** is installed on your PC.
2. Open a terminal in the project folder and run: `npm install`
3. Start the server: `node server.js`
4. Open a web browser and go to: `http://localhost:3636` (or your PC's IP to access from a phone).
*(Note: Ensure Windows Firewall allows connections on port 3636).*

---

## 6. Required Parts & Tools

| Part | Why it's needed |
|------|-----------------|
| Raspberry Pi Pico W | Main controller (MCU). Reads the sensors, runs the control logic and connects to Wi-Fi. |
| DHT22 sensor | Input. Measures air temperature and humidity (more accurate than DHT11). |
| Soil moisture sensor | Input. Measures how dry the soil is. Triggers the watering logic. |
| Water level sensor | Input. Detects floods (indoor) or rain (outdoor). |
| LED (+ 220Ω resistor) | Output. Simulates the water pump: LED ON = pump running. |
| Active buzzer | Output. Sound alert when flooding is detected or soil is critically dry. |
| Breadboard + jumper wires | Connects all parts together without soldering. |
| Micro-USB cable | Powers the Pico W and uploads code. |
| Arduino IDE | Software used to write and upload C++ code to the Pico W. |
| Node.js + VS Code | Software used to run the backend server and host the web dashboard. |

---

## 7. Development Limits & Future Work

- **Sensor Calibration:** The soil moisture threshold (Raw > 3000) requires manual calibration depending on the soil type and sensor. 
- **Water Sensor Logic:** Inverted logic (lower ADC value = wetter). Handled in the code logic.
- **Simulated Pump:** Real irrigation using a physical pump and water reservoir is currently out of scope for this version (simulated via LED).
- **Future Work:** Add a 5V Relay + DC Water Pump. Implement a "water tank empty" safety cutoff using the water level sensor.

---

## 8. Language & Tools

- **Microcontroller Language:** C++ (Arduino Framework)
- **Backend:** JavaScript (Node.js, Express)
- **Frontend:** HTML, CSS, JavaScript (Socket.IO for real-time)
- **Database:** SQLite (Built into Node.js)
- **IDE:** Arduino IDE (for hardware) & Visual Studio Code (for backend/web)

---

## 9. Purchase Links

| Item | Link |
|------|------|
| Raspberry Pi Pico W | https://fi.farnell.com/raspberry-pi/raspberry-pi-pico-w/raspberry-pi-board-arm-cortex/dp/3996082 |
| DHT11/DHT22 Temperature & Humidity Sensor | https://www.partco.fi/en/arduino/arduino-playground/19992-dht11.html |
| Capacitive Soil Moisture Sensor | https://www.partco.fi/en/diy-kits/grove/23577-seeed-101020614.html |
| 5V Relay Module (1-Channel, Opto-isolated) *(future work)* | https://www.partco.fi/en/electromechanics/relays/relay-modules/23387-relaymod-1-iso.html |
| Vesipumppu (DC Water Pump) *(future work)* | https://www.partco.fi/fi/saehkoemekaniikka/moottorit/dc-moottorit/20206-mot-diy61289p.html |

### Parts usually available in the school lab (no purchase link needed)

- **LED** — Simulates the pump (ON = watering). Available in the lab.
- **Active buzzer** — Audio alert for flooding/dry conditions. Available in the lab.
- **Breadboard + jumper wires** — Available in the lab.
- **Micro-USB cable** — Available in the lab.

**VIDEO LINKS TO FULL OPERATIONAL DEMONSTRATION**: https://www.youtube.com/watch?v=3HhMnnCQGWs

---
*Developed by DUC HIEU NGUYEN & Pratibha.*
