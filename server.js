const path = require("path");
const express = require("express");
const http = require("http");
const { Server } = require("socket.io");
const SmartHomeSimulator = require("./simulator");

const app = express();
const server = http.createServer(app);
const io = new Server(server);

const PORT = 3000;

app.use(express.static(path.join(__dirname, "SmartHomeWebsite", "public")));

const simulator = new SmartHomeSimulator();

simulator.on("data", (data) => {
    io.emit("sensorUpdate", data);
});

simulator.on("event", (message) => {
    io.emit("systemEvent", {
        message,
        timestamp: new Date().toISOString()
    });

    console.log("[EVENT]", message);
});

io.on("connection", (socket) => {
    console.log("Website connected:", socket.id);

    socket.emit("connectionStatus", {
        connected: true,
        mode: "SIMULATION"
    });

    socket.on("deviceCommand", (command) => {
        console.log("[COMMAND]", command);

        const accepted = simulator.command(command);

        socket.emit("commandResponse", {
            command,
            accepted
        });
    });

    socket.on("disconnect", () => {
        console.log("Website disconnected:", socket.id);
    });
});

simulator.start();

server.listen(PORT, () => {
    console.log("----------------------------------");
    console.log("Smart Home Backend is running");
    console.log(`Website: http://localhost:${PORT}`);
    console.log("Mode: SIMULATION");
    console.log("----------------------------------");
});
