# [Embedded Systems] -- Project Plan

## 1. Our Idea

A Smart Plant Monitor & Auto-Watering Simulation using a Raspberry Pi Pico W. The system measures soil moisture and air temperature/humidity. When the soil is dry, the controller activates the "watering" output (an LED simulating the pump, plus a buzzer alert) and sends the real-time status to a mobile phone over Wi-Fi using MQTT.

## 2. Project Structure

**Flow**

- **Initialize:** On power-up, the Pico W sets up the input/output pins, configures the sensors and connects to Wi-Fi.
- **Read Sensors:** The system continuously reads soil moisture and air temperature/humidity.
- **Control Logic:** If soil moisture drops below 20% (dry), the LED (simulated pump) turns on for 5 seconds and the buzzer beeps.
- **Wireless Transmission:** Temperature, humidity, soil moisture and pump status (ON/OFF) are published over Wi-Fi (MQTT) and shown on a phone.

**Hardware Structure**

- **MCU (Main Brain):** Raspberry Pi Pico W — sensor reading, control logic and Wi-Fi transmission.
- **Inputs (Sensors):**
  - Soil Moisture Sensor — measures soil wetness.
  - DHT11 — measures air temperature and humidity.
- **Outputs (Actuators):**
  - LED — simulates the water pump (ON = watering).
  - Active buzzer — audio alert when soil is too dry.
- **Connectivity:** Wi-Fi telemetry to a phone via MQTT (test.mosquitto.org) and the MQTT Dashboard app.
- **Future work:** replace the LED with a 5V relay + water pump with no change to the control logic.

**Block Diagram**

![System block
