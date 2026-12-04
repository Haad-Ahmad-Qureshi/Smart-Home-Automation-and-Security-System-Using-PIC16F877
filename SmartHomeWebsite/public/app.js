// DEMO MODE: These values are not coming from the PIC yet.

let devices = {
    light: true,
    fan: false
};

const temperatureHistory = [26, 27, 27, 28, 29, 28, 29, 30, 29, 29];

function updateDate() {
    document.getElementById("currentDate").textContent =
        new Date().toLocaleString();
}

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

    document.getElementById("lightStatus").textContent =
        devices.light ? "ON" : "OFF";
}

function toggleDevice(device) {
    devices[device] = !devices[device];

    updateDeviceUI();

    addEvent(
        device.toUpperCase() + " changed to " +
        (devices[device] ? "ON" : "OFF"),
        "Local dashboard preview only"
    );
}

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

// Draw a simple temperature chart without external libraries.
function drawChart() {
    const canvas = document.getElementById("temperatureChart");
    const ctx = canvas.getContext("2d");

    const width = canvas.clientWidth;
    const height = 220;
    const ratio = window.devicePixelRatio || 1;

    canvas.width = width * ratio;
    canvas.height = height * ratio;
    ctx.scale(ratio, ratio);

    const left = 35;
    const right = width - 15;
    const top = 20;
    const bottom = height - 30;

    ctx.clearRect(0, 0, width, height);

    // Horizontal grid lines and labels.
    ctx.font = "11px Arial";
    ctx.fillStyle = "#8791a4";
    ctx.strokeStyle = "#edf0f5";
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
            (temperatureHistory.length - 1),
        y: bottom - ((value - 20) / 20) * (bottom - top)
    }));

    ctx.strokeStyle = "#3478db";
    ctx.lineWidth = 3;
    ctx.beginPath();

    points.forEach((point, index) => {
        if (index === 0) ctx.moveTo(point.x, point.y);
        else ctx.lineTo(point.x, point.y);
    });

    ctx.stroke();

    points.forEach(point => {
        ctx.beginPath();
        ctx.arc(point.x, point.y, 3, 0, Math.PI * 2);
        ctx.fillStyle = "#3478db";
        ctx.fill();
    });
}

updateDate();
updateDeviceUI();
drawChart();

window.addEventListener("resize", drawChart);