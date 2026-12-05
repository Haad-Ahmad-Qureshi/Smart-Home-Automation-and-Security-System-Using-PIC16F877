
const socket = io();

// Latest readings received from the backend
let devices = {
    light: true,
    fan: false
};

let sensorData = {
    temperature: 29,
    motion: "Clear",
    gas: "Normal",
    light: "ON",
    fan: "OFF",
    intrusions: 0,
    ldrADC: 450,
    mq2DO: "HIGH/NORMAL"
};

const temperatureHistory = [26, 27, 27, 28, 29, 28, 29, 30, 29, 29];

const MAX_HISTORY = 20;

// --------------------------------
// DATE AND TIME
// --------------------------------

function updateDate() {
    document.getElementById("currentDate").textContent =
        new Date().toLocaleString();
}

setInterval(updateDate, 1000);
updateDate();

// --------------------------------
// CONNECTION STATUS
// --------------------------------

function setConnectionStatus(connected, message) {
    const text = document.getElementById("connectionText");
    const dot = document.getElementById("connectionDot");
    const backend = document.getElementById("backendStatus");

    text.textContent = message;
    backend.textContent = connected ? "Connected" : "Disconnected";

    backend.className = connected ? "normal" : "danger";

    dot.style.background = connected ? "#16b981" : "#ef4444";
}

socket.on("connect", () => {
    setConnectionStatus(true, "Simulation Mode – Backend Connected");
    addEvent("Backend connected", "Socket.IO connection established");
});

socket.on("disconnect", () => {
    setConnectionStatus(false, "Backend Disconnected");
    addEvent("Backend disconnected", "Connection to server lost");
});

socket.on("connect_error", () => {
    setConnectionStatus(false, "Unable to connect to backend");
});

socket.on("connectionStatus", (status) => {
    if (status.connected) {
        document.getElementById("picStatus").textContent = "Simulation";
        document.getElementById("uartStatus").textContent = "Simulated";
    }
});

// --------------------------------
// RECEIVE LIVE SENSOR DATA
// --------------------------------

socket.on("sensorUpdate", (data) => {
    sensorData = data;

    devices.light = data.light === "ON";
    devices.fan = data.fan === "ON";

    updateSensorUI();
    updateDeviceUI();
    updateSystemStatus();

    // Add temperature to chart history
    temperatureHistory.push(Number(data.temperature));

    if (temperatureHistory.length > MAX_HISTORY) {
        temperatureHistory.shift();
    }

    drawChart();
});

// --------------------------------
// UPDATE SENSOR CARDS
// --------------------------------

function updateSensorUI() {
    const temperature = Number(sensorData.temperature);
    const gasAlert = sensorData.gas === "ALERT";
    const motionDetected = sensorData.motion === "Detected";

    document.getElementById("temperature").textContent =
        temperature;

    const temperatureStatus =
        document.getElementById("temperatureStatus");

    if (temperature >= 38) {
        temperatureStatus.textContent = "High temperature";
        temperatureStatus.className = "danger";
    } else if (temperature >= 35) {
        temperatureStatus.textContent = "Temperature elevated";
        temperatureStatus.className = "warning";
    } else {
        temperatureStatus.textContent = "Normal temperature";
        temperatureStatus.className = "normal";
    }

    // Gas detection
    const gasStatus = document.getElementById("gasStatus");
    const gasDescription = document.getElementById("gasDescription");

    if (gasAlert) {
        gasStatus.textContent = "ALERT";
        gasDescription.textContent = "Gas detected!";
        gasDescription.className = "danger";
    } else {
        gasStatus.textContent = "Normal";
        gasDescription.textContent = "No gas detected";
        gasDescription.className = "normal";
    }

    // Motion detection
    const motionStatus = document.getElementById("motionStatus");
    const motionDescription =
        document.getElementById("motionDescription");

    if (motionDetected) {
        motionStatus.textContent = "Detected";
        motionDescription.textContent = "Motion detected!";
        motionDescription.className = "warning";
    } else {
        motionStatus.textContent = "Clear";
        motionDescription.textContent = "No motion detected";
        motionDescription.className = "normal";
    }

    // Light status
    document.getElementById("lightStatus").textContent =
        sensorData.light;

    // Intrusion counter
    document.getElementById("intrusionCount").textContent =
        sensorData.intrusions;
}

// --------------------------------
// DEVICE CONTROL UI
// --------------------------------

function updateDeviceUI() {
    const lightButton = document.getElementById("lightButton");
    const fanButton = document.getElementById("fanButton");

    lightButton.textContent = devices.light ? "Turn OFF" : "Turn ON";
    lightButton.className =
        "control-btn " + (devices.light ? "on" : "off");

    fanButton.textContent = devices.fan ? "Turn OFF" : "Turn ON";
    fanButton.className =
        "control-btn " + (devices.fan ? "on" : "off");

    document.getElementById("lightMode").textContent =
        "Currently " + (devices.light ? "ON" : "OFF");

    document.getElementById("fanMode").textContent =
        "Currently " + (devices.fan ? "ON" : "OFF");
}

// --------------------------------
// SEND COMMANDS TO BACKEND
// --------------------------------

function toggleDevice(device) {
    if (!socket.connected) {
        addEvent("Command failed", "Backend is disconnected");
        return;
    }

    const currentlyOn = devices[device];

    const command =
        device.toUpperCase() + (currentlyOn ? " OFF" : " ON");

    socket.emit("deviceCommand", command);

    addEvent("Command sent: " + command, "Waiting for backend response");
}

socket.on("commandResponse", (response) => {
    if (response.accepted) {
        addEvent(
            "Command accepted",
            response.command
        );
    } else {
        addEvent(
            "Command rejected",
            "Safety rule may have prevented " + response.command
        );
    }
});

// --------------------------------
// SYSTEM STATUS
// --------------------------------

function updateSystemStatus() {
    const alarm = document.getElementById("alarmStatus");

    if (sensorData.gas === "ALERT") {
        alarm.textContent = "ACTIVE";
        alarm.className = "danger";
    } else {
        alarm.textContent = "Inactive";
        alarm.className = "normal";
    }
}

// --------------------------------
// EVENT HISTORY
// --------------------------------

function addEvent(title, description) {
    const event = document.createElement("div");
    event.className = "event";

    const dot = document.createElement("span");
    dot.className = "event-dot";

    const details = document.createElement("div");

    const heading = document.createElement("strong");
    heading.textContent = title;

    const paragraph = document.createElement("p");
    paragraph.textContent = description;

    const time = document.createElement("small");
    time.textContent = new Date().toLocaleTimeString();

    details.append(heading, paragraph);
    event.append(dot, details, time);

    const eventList = document.getElementById("eventList");
    eventList.prepend(event);

    while (eventList.children.length > 8) {
        eventList.lastElementChild.remove();
    }
}

socket.on("systemEvent", (event) => {
    addEvent(event.message, "Simulator event");
});

// --------------------------------
// TEMPERATURE CHART
// --------------------------------

function drawChart() {
    const canvas = document.getElementById("temperatureChart");
    if (!canvas) return;

    const ctx = canvas.getContext("2d");

    const width = canvas.clientWidth;
    if (width === 0) return;

    const height = 220;
    const ratio = window.devicePixelRatio || 1;

    canvas.width = width * ratio;
    canvas.height = height * ratio;

    ctx.setTransform(ratio, 0, 0, ratio, 0, 0);

    const left = 35;
    const right = width - 15;
    const top = 20;
    const bottom = height - 30;

    ctx.clearRect(0, 0, width, height);

    // Grid and labels
    ctx.font = "11px Arial";
    ctx.fillStyle = "#94a3b8";
    ctx.strokeStyle = "#273449";
    ctx.lineWidth = 1;

    for (let value = 20; value <= 40; value += 5) {
        const y = bottom - ((value - 20) / 20) * (bottom - top);

        ctx.beginPath();
        ctx.moveTo(left, y);
        ctx.lineTo(right, y);
        ctx.stroke();

        ctx.fillText(value + "°", 3, y + 4);
    }

    const points = temperatureHistory.map((value, index) => ({
        x: left + index * (right - left) /
            Math.max(temperatureHistory.length - 1, 1),

        y: bottom - ((value - 20) / 20) * (bottom - top)
    }));

    // Temperature line
    ctx.strokeStyle = "#38bdf8";
    ctx.lineWidth = 3;
    ctx.beginPath();

    points.forEach((point, index) => {
        if (index === 0) {
            ctx.moveTo(point.x, point.y);
        } else {
            ctx.lineTo(point.x, point.y);
        }
    });

    ctx.stroke();

    // Data points
    points.forEach(point => {
        ctx.beginPath();
        ctx.arc(point.x, point.y, 3, 0, Math.PI * 2);
        ctx.fillStyle = "#38bdf8";
        ctx.fill();
    });
}

// --------------------------------
// INITIALIZATION
// --------------------------------

updateDeviceUI();
drawChart();

window.addEventListener("resize", drawChart);
