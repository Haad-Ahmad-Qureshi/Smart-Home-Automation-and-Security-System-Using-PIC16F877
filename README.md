# Smart Home Automation and Security System Using PIC16F877A

## Project Overview

The **Smart Home Automation and Security System** is an embedded systems project developed using the PIC16F877A microcontroller. It integrates multiple sensors, actuators, and a web-based dashboard to provide real-time monitoring, security alerts, and remote appliance control.

The system monitors environmental conditions such as temperature, gas leakage, motion, and light intensity. It also allows users to control electrical appliances, including lights and fans, through a website.

The project combines **microcontroller programming, sensor interfacing, UART serial communication, Proteus simulation, and full-stack web development**.

## Key Features

- Real-time temperature monitoring using the LM35 sensor.
- Motion detection using a PIR sensor.
- Gas leakage detection using the MQ-2 sensor.
- Light intensity monitoring using an LDR.
- Automatic and manual control of lights and fans.
- Relay-based appliance switching.
- Buzzer alerts for security and gas-related events.
- LCD display for local system monitoring.
- Real-time sensor data visualization on a web dashboard.
- Two-way communication between the PIC microcontroller and website.
- Website-based control of physical appliances.

## Hardware Components

| Component | Purpose |
|---|---|
| PIC16F877A | Main microcontroller |
| LM35 | Temperature measurement |
| PIR Sensor | Motion detection |
| MQ-2 Gas Sensor | Gas leakage detection |
| LDR | Light intensity detection |
| 16x2 LCD | Local information display |
| Relay Modules | Switching lights and fans |
| Buzzer | Audible alerts |
| USB-to-TTL Converter (CH340) | Serial communication with computer |
| Crystal Oscillator | Microcontroller clock |
| Power Supply | Circuit power |
| Connecting Wires | Hardware interfacing |

## Hardware Implementation

The hardware is built around the PIC16F877A, which processes sensor inputs and controls the connected output devices.

The sensors provide environmental information to the microcontroller. Based on programmed conditions, the PIC controls the relays, buzzer, and LCD.

A USB-to-TTL converter provides UART communication between the PIC16F877A and the computer. This connection allows the Node.js backend to receive sensor readings and transmit appliance-control commands to the microcontroller.

### Hardware Functionalities

1. **Temperature Monitoring:** The LM35 provides analog temperature readings that are converted using the PIC's ADC.
2. **Motion Detection:** The PIR sensor detects movement and provides a digital signal to the microcontroller.
3. **Gas Detection:** The MQ-2 module provides a digital output indicating whether its configured gas threshold has been exceeded.
4. **Light Detection:** The LDR measures ambient light intensity through an analog voltage divider circuit.
5. **Appliance Control:** Relay modules allow the PIC to switch connected lights and fans.
6. **Security Alerts:** The buzzer provides audible alerts for configured security and gas detection conditions.
7. **LCD Monitoring:** The LCD displays sensor readings and system status locally.

## Proteus Simulation

Proteus is used for circuit design and simulation of the smart home system.

The simulation helps verify the microcontroller connections, sensor interfacing, output control, and overall circuit behavior before or alongside physical hardware implementation.

**Simulation coverage includes:**
- PIC16F877A circuit configuration.
- Sensor input interfacing.
- LCD display operation.
- Output control and relay interfacing.
- Microcontroller-based automation logic.

Refer to the Proteus project files included in this repository to explore the circuit design.

## Website Dashboard

A web-based dashboard was developed to monitor the smart home system and control appliances through a browser.

The dashboard communicates with the PIC16F877A through a Node.js backend, allowing real-time sensor updates and device-control commands.

### Website Features

- Live temperature readings.
- Gas sensor status.
- Motion detection status.
- Light intensity monitoring.
- Light ON/OFF control.
- Fan ON/OFF control.
- System connection status.
- Intrusion count and system events.
- Real-time updates without refreshing the page.
- Dark-themed dashboard interface.

### Technologies Used

| Technology | Purpose |
|---|---|
| HTML5 | Website structure |
| CSS3 | Styling and dashboard design |
| JavaScript | Frontend functionality |
| Node.js | Backend runtime |
| Express.js | Web server |
| Socket.IO | Real-time, bidirectional communication |
| SerialPort | UART communication with PIC |
| ReadlineParser | Processing serial data line by line |
| Canvas API | Sensor data visualization |

## System Architecture

The project follows this communication architecture:

```text
       SMART HOME HARDWARE
              |
              v
        PIC16F877A
              |
              | UART Serial Communication
              v
       USB-to-TTL (CH340)
              |
              | USB / COM Port
              v
       NODE.JS BACKEND
       Express + Socket.IO
              |
              | Real-Time Communication
              v
        WEB DASHBOARD
       HTML + CSS + JavaScript
```

### Data Communication

**Hardware to Website:**

1. Sensors provide input to the PIC16F877A.
2. The microcontroller processes the sensor readings.
3. Sensor information is transmitted through UART.
4. The USB-to-TTL converter sends the serial data to the computer.
5. Node.js receives the data through the SerialPort library.
6. The backend processes the incoming data.
7. Socket.IO broadcasts updates to the connected website.
8. The dashboard updates the sensor information in real time.

**Website to Hardware:**

1. The user clicks a light or fan control button.
2. JavaScript sends a command through Socket.IO.
3. The Node.js backend receives the command.
4. The backend transmits the command through the serial port.
5. The PIC16F877A receives and processes the command.
6. The corresponding relay switches the appliance.

## Software Requirements

- MPLAB X IDE
- MPLAB XC8 Compiler
- Proteus Design Suite
- Node.js and npm
- Visual Studio Code or another code editor
- Web browser
- USB-to-TTL CH340 driver

## Running the Website Locally

### 1. Clone the Repository

```bash
git clone https://github.com/Haad-Ahmad-Qureshi/Smart-Home-Automation-and-Security-System-Using-PIC16F877.git
```

### 2. Open the Project Directory

```bash
cd Smart-Home-Automation-and-Security-System-Using-PIC16F877
```

### 3. Install Dependencies

```bash
npm install
```

If dependencies are not already listed in `package.json`, install them using:

```bash
npm install express socket.io serialport @serialport/parser-readline
```

### 4. Configure the Serial Port

Open `server.js` and verify the serial configuration:

```javascript
const SERIAL_PORT = "COM6";
const BAUD_RATE = 9600;
```

Change the COM port according to the port assigned to your USB-to-TTL converter.

Make sure the PIC and USB-to-TTL converter are connected correctly.

**Note:** Close Tera Term or any other serial terminal before starting the backend because only one application can normally access the same COM port at a time.

### 5. Start the Backend

```bash
node server.js
```

### 6. Open the Dashboard

Visit:

```text
http://localhost:3000
```

Keep the backend terminal running while using the hardware-connected dashboard.

## Communication Protocol

The project uses UART (Universal Asynchronous Receiver/Transmitter) for serial communication between the PIC16F877A and the computer.

| Parameter | Configuration |
|---|---|
| Communication | UART |
| Baud Rate | 9600 |
| Data Bits | 8 |
| Stop Bits | 1 |
| Parity | None |
| Interface | USB-to-TTL CH340 |
| Serial Port | COM6 (configurable) |

Socket.IO is used for real-time bidirectional communication between the frontend and backend.

## Project Directory Structure

```text
Smart-Home-Automation-and-Security-System-Using-PIC16F877/
│
├── SmartHomeWebsite/
│   └── public/
│       ├── index.html
│       ├── style.css
│       └── app.js
│
├── server.js
├── simulator.js
├── package.json
├── package-lock.json
├── .gitignore
│
├── Hardware/
│   └── Hardware implementation files
│
├── Proteus/
│   └── Proteus simulation files
│
└── README.md
```

*The Hardware and Proteus folder names are suggested organizational names; adjust this section to match the actual repository contents.*

## Learning Outcomes

Through this project, we gained practical experience in:

- PIC16F877A microcontroller programming.
- Embedded C programming using MPLAB XC8.
- Analog and digital sensor interfacing.
- ADC configuration and sensor data processing.
- UART serial communication.
- Timer and interrupt-based programming.
- Relay and actuator interfacing.
- Circuit simulation using Proteus.
- Frontend development using HTML, CSS, and JavaScript.
- Backend development using Node.js and Express.
- Real-time communication using Socket.IO.
- Integrating embedded hardware with a web-based application.

## Future Improvements

- Cloud-based monitoring and remote appliance control.
- Mobile application integration.
- Secure user authentication.
- Historical sensor data storage and analytics.
- Advanced notifications for security events.
- Improved sensor calibration and fault detection.
- Dedicated gateway for continuous hardware connectivity.

## Authors

**Haad Ahmad Qureshi**

Developed as an academic embedded systems project.

## Project Information

- **Project:** Smart Home Automation and Security System
- **Microcontroller:** PIC16F877A
- **Domain:** Embedded Systems, IoT, and Web Development
- **Institution:** FAST National University of Computer and Emerging Sciences, Lahore

---

**If you find this project useful, consider giving the repository a star!**
