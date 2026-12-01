
# ☀️ Solar-Powered IoT Car

A smart **solar-powered vehicle** combining **renewable energy**, **embedded systems** and **real-time IoT monitoring**.

Developed as part of our **SEM301 IoT academic project**.

## 🚀 Key Features

- **Solar energy harvesting and battery charging.**
- **Automatic forward and backward movement.**
- **Obstacle detection** with a **20 cm safety threshold**.
- **Automatic stop** when an obstacle is detected ahead.
- **Light intensity monitoring.**
- **Voltage, current and power monitoring.**
- **Wireless communication using Wi-Fi and MQTT.**
- **Node-RED dashboard** for visualization and alerts.
- **Automatic Wi-Fi and MQTT reconnection.**

## 🛠️ Technologies

### Software

- **Arduino IDE**
- **C++**
- **MQTT / HiveMQ**
- **Node-RED**

### Hardware

- **ESP32**
- **Solar panel (6V / 2W)**
- **TP4056 charging module**
- **18650 lithium battery**
- **TB6612FNG motor driver**
- **HC-SR04 ultrasonic sensor**
- **BH1750 light sensor**
- **INA219 current and voltage sensor**
- **Two DC motors and 2WD chassis**

## ⚙️ System Architecture

**Energy chain:**

Solar Panel → TP4056 → Battery → Motor Driver → DC Motors

**Data chain:**

Sensors → ESP32 → Wi-Fi → MQTT HiveMQ → Node-RED Dashboard

## 📊 IoT Dashboard

The dashboard is designed to display:

- **Distance (cm)**
- **Light intensity (lux)**
- **Voltage (V)**
- **Current (mA)**
- **Power (mW)**
- **Obstacle detection alerts**
- **Historical sensor charts**

Dashboard demonstration images contain simulated data.

## 🔧 Getting Started

1. Open the firmware using **Arduino IDE**.
2. Install the **ESP32 board package**.
3. Install **PubSubClient, BH1750 and Adafruit INA219** libraries.
4. Configure your local **Wi-Fi credentials**.
5. Upload the firmware to the **ESP32**.
6. Configure **Node-RED** to receive MQTT telemetry.

**Never publish personal Wi-Fi credentials.**

## 📌 Project Status

**Academic IoT prototype.**

Solar charging integration and complete system validation remain subject to further testing.

## 👩‍💻 Project Team

- **Rania Hammami**
- **Douaa Medimagh**

## 🎓 Academic Project

- **Module:** SEM301 - IoT
- **Date:** November 2026

## 📸 Project Preview

![Solar Car Prototype](images/prototype_voiture_solaire.png)

## 📊 Node-RED Dashboard (Simulation)

![Dashboard](images/dashboard_node_red.png)

## 📄 Project Report

[View the complete project report](docs/rapport.pdf)

---

☀️ **Renewable Energy | Embedded Systems | Internet of Things**





## Project Preview
![Solar Car Prototype](images/prototype_voiture_solaire.png)
## Node-RED Dashboard (Simulation)
![Dashboard](images/dashboard_node_red.png)
