
const EventEmitter = require("events");

class SmartHomeSimulator extends EventEmitter {
    constructor() {
        super();

        this.state = {
            temperature: 29,
            motion: "Clear",
            gas: "Normal",
            light: "ON",
            fan: "OFF",
            intrusions: 0,
            ldrADC: 450,
            mq2DO: "HIGH/NORMAL",
            connected: true
        };

        this.timer = null;
    }

    start() {
        if (this.timer) return;

        this.timer = setInterval(() => {
            this.updateSensors();
            this.emit("data", {
                ...this.state,
                timestamp: new Date().toISOString()
            });
        }, 1500);

        this.emit("data", {
            ...this.state,
            timestamp: new Date().toISOString()
        });
    }

    updateSensors() {
        // Simulate changing temperature
        this.state.temperature = Math.max(
            24,
            Math.min(40, this.state.temperature + (Math.random() * 2 - 1))
        );
        this.state.temperature = Math.round(this.state.temperature * 10) / 10;

        // Simulate LDR readings
        this.state.ldrADC = Math.floor(Math.random() * 1024);

        // Simulate motion detection
        if (Math.random() < 0.15) {
            this.state.motion =
                this.state.motion === "Clear" ? "Detected" : "Clear";

            if (this.state.motion === "Detected") {
                this.state.intrusions++;
                this.emit("event", "Motion detected!");
            }
        }

        // Simulate gas detection
        if (Math.random() < 0.05) {
            this.state.gas =
                this.state.gas === "Normal" ? "ALERT" : "Normal";

            this.state.mq2DO =
                this.state.gas === "ALERT" ? "LOW/GAS" : "HIGH/NORMAL";

            this.emit(
                "event",
                this.state.gas === "ALERT"
                    ? "Gas alert detected!"
                    : "Gas levels normal"
            );
        }

        // Automatic fan control
        if (this.state.gas === "ALERT" || this.state.temperature >= 35) {
            this.state.fan = "ON";
        } else if (this.state.fan === "ON") {
            this.state.fan = "OFF";
        }

        // Automatic light control based on simulated LDR
        // This is only a demonstration threshold.
        if (this.state.ldrADC < 350) {
            this.state.light = "ON";
        } else if (this.state.ldrADC > 650) {
            this.state.light = "OFF";
        }
    }

    command(command) {
        const commands = {
            "LIGHT ON": () => {
                this.state.light = "ON";
            },
            "LIGHT OFF": () => {
                this.state.light = "OFF";
            },
            "FAN ON": () => {
                this.state.fan = "ON";
            },
            "FAN OFF": () => {
                if (this.state.gas !== "ALERT") {
                    this.state.fan = "OFF";
                }
            }
        };

        if (!commands[command]) {
            return false;
        }

        commands[command]();

        this.emit("event", `Command received: ${command}`);

        this.emit("data", {
            ...this.state,
            timestamp: new Date().toISOString()
        });

        return true;
    }

    stop() {
        if (this.timer) {
            clearInterval(this.timer);
            this.timer = null;
        }
    }
}

module.exports = SmartHomeSimulator;
