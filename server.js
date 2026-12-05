
const path = require("path");
const express = require("express");
const http = require("http");
const { Server } = require("socket.io");

const { SerialPort } = require("serialport");
const { ReadlineParser } = require("@serialport/parser-readline");

const app = express();
const server = http.createServer(app);
const io = new Server(server);

const PORT = 3000;

// PIC UART configuration
const SERIAL_PORT = "COM6";
const BAUD_RATE = 9600;

// Serve website
app.use(
    express.static(
        path.join(__dirname, "SmartHomeWebsite", "public")
    )
);

// Latest actual PIC readings
let latestData = null;
let hardwareConnected = false;

// Create serial connection
const picPort = new SerialPort({
    path: SERIAL_PORT,
    baudRate: BAUD_RATE,
    dataBits: 8,
    stopBits: 1,
    parity: "none",
    autoOpen: false
});

// Read incoming messages line by line
const parser = picPort.pipe(
    new ReadlineParser({ delimiter: "\n" })
);

// Parse PIC messages
parser.on("data", (rawLine) => {

    const line = rawLine.trim();

    // Ignore startup messages and unrelated text
    if (!line.includes("Temp:")) {
        console.log("[PIC]", line);
        return;
    }

    console.log("[PIC DATA]", line);

    // Start with the previous readings
    const data = latestData ? { ...latestData } : {
        temperature: null,
        motion: "Unknown",
        gas: "Unknown",
        light: "Unknown",
        fan: "Unknown",
        intrusions: 0,
        ldrADC: null,
        mq2DO: "Unknown"
    };

    // Extract temperature
    const temp = line.match(/Temp:\s*(-?\d+(?:\.\d+)?)\s*C/i);
    if (temp) data.temperature = Number(temp[1]);

    // Extract motion
    const motion = line.match(/Motion:\s*([^|]+)/i);
    if (motion) data.motion = motion[1].trim();

    // Extract gas status
    const gas = line.match(/Gas:\s*([^|]+)/i);
    if (gas) data.gas = gas[1].trim();

    // Extract light status
    const light = line.match(/Light:\s*([^|]+)/i);
    if (light) data.light = light[1].trim();

    // Extract fan status
    const fan = line.match(/Fan:\s*([^|]+)/i);
    if (fan) data.fan = fan[1].trim();

    // Extract intrusion count
    const intrusions = line.match(/Intrusions:\s*(\d+)/i);
    if (intrusions) data.intrusions = Number(intrusions[1]);

    // Extract LDR ADC value
    const ldr = line.match(/LDR\s*ADC:\s*(\d+)/i);
    if (ldr) data.ldrADC = Number(ldr[1]);

    // Extract MQ2 digital output if available
    const mq2 = line.match(/MQ2\s*DO:\s*([^|]+)/i);
    if (mq2) data.mq2DO = mq2[1].trim();

    data.timestamp = new Date().toISOString();

    latestData = data;

    // Send actual PIC readings to website
    io.emit("sensorUpdate", data);
});

// Serial connection opened
picPort.on("open", () => {

    hardwareConnected = true;

    console.log("[UART] Connected to PIC successfully!");

    io.emit("connectionStatus", {
        connected: true,
        mode: "HARDWARE"
    });

    io.emit("systemEvent", {
        message: "PIC hardware connected successfully",
        timestamp: new Date().toISOString()
    });
});

// Serial errors
picPort.on("error", (error) => {

    console.error("[UART ERROR]", error.message);

    hardwareConnected = false;

    io.emit("connectionStatus", {
        connected: false,
        mode: "HARDWARE"
    });
});

// Serial connection closed
picPort.on("close", () => {

    hardwareConnected = false;

    console.log("[UART] PIC connection closed");

    io.emit("connectionStatus", {
        connected: false,
        mode: "HARDWARE"
    });
});

// Website connections
io.on("connection", (socket) => {

    console.log("[WEBSITE] Connected:", socket.id);

    socket.emit("connectionStatus", {
        connected: hardwareConnected,
        mode: "HARDWARE"
    });

    // Send latest readings immediately
    if (latestData) {
        socket.emit("sensorUpdate", latestData);
    }

    // Receive commands from website
    socket.on("deviceCommand", (command) => {

        console.log("[COMMAND]", command);

        const allowedCommands = [
            "LIGHT ON",
            "LIGHT OFF",
            "LIGHT AUTO",
            "FAN ON",
            "FAN OFF",
            "FAN AUTO",
            "AUTO",
            "HELP",
            "STATUS"
        ];

        if (!allowedCommands.includes(command)) {
            socket.emit("commandResponse", {
                command,
                accepted: false,
                message: "Invalid command"
            });
            return;
        }

        if (!picPort.isOpen) {
            socket.emit("commandResponse", {
                command,
                accepted: false,
                message: "PIC is not connected"
            });
            return;
        }

        // Send command to PIC with newline
        picPort.write(command + "\r\n", (error) => {

            if (error) {
                console.error("[UART WRITE ERROR]", error.message);

                socket.emit("commandResponse", {
                    command,
                    accepted: false,
                    message: error.message
                });

                return;
            }

            console.log("[UART SENT]", command);

            socket.emit("commandResponse", {
                command,
                accepted: true,
                message: "Command sent to PIC"
            });
        });
    });

    socket.on("disconnect", () => {
        console.log("[WEBSITE] Disconnected:", socket.id);
    });
});

// Start serial connection
picPort.open((error) => {

    if (error) {
        console.error("[UART CONNECTION ERROR]", error.message);
        console.log("Check COM6, USB connection and Tera Term.");
    }
});

// Start website server
server.listen(PORT, () => {

    console.log("----------------------------------");
    console.log("Smart Home Backend is running");
    console.log(`Website: http://localhost:${PORT}`);
    console.log(`UART Port: ${SERIAL_PORT}`);
    console.log(`Baud Rate: ${BAUD_RATE}`);
    console.log("Mode: REAL HARDWARE");
    console.log("----------------------------------");

});
