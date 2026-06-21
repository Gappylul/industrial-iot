# Industrial-IoT Telemetry System

A lightweight sensor pipeline that reads temperature and light levels from an STM32 microcontroller, forwards the data over serial via a Go gateway, and persists it on a Raspberry Pi running a Flask receiver.

```
[STM32 Nucleo F401RE] --serial--> [Go Gateway] --HTTP--> [Raspberry Pi / Flask]
   LDR + Thermistor        USB          JSON POST          ~/telemetry/data.log
   OLED display
```

---

## Hardware

| Component           | Quantity | Notes                     |
|---------------------|----------|---------------------------|
| STM32 Nucleo F401RE | 1        | Microcontroller           |
| NTC Thermistor      | 1        | Connected to `PA1`        |
| Photoresistor (LDR) | 1        | Connected to `PA0`        |
| Resistor 10 kΩ      | 2        | Pull-down for each sensor |
| 0.96" OLED Display  | 1        | I²C, address `0x3C`       |

### Wiring

```
Thermistor  → PA1 (ADC) + 10kΩ pull-down to GND
LDR         → PA0 (ADC) + 10kΩ pull-down to GND
OLED SDA    → PB7
OLED SCL    → PB6
OLED VCC    → 3.3V
OLED GND    → GND
```

---

## Project Structure

```
.
├── firmware/          # PlatformIO project (STM32)
│   ├── src/main.cpp
│   └── platformio.ini
├── gateway/           # Go serial-to-HTTP forwarder
│   └── main.go
└── telemetry/         # Raspberry Pi Flask server
    ├── receiver.py
    └── telemetry.service
```

---

## Firmware (STM32)

### Requirements

- [PlatformIO](https://platformio.org/) (VS Code extension, CLion, or CLI)

### Dependencies

Declared in `platformio.ini`, installed automatically:

- `adafruit/Adafruit SSD1306 @ ^2.5.7`
- `adafruit/Adafruit GFX Library @ ^1.11.5`
- `bblanchon/ArduinoJson @ ^6.21.3`

### Build & Flash

```bash
pio run --target upload
```

The board reads both sensors every second, displays the values on the OLED, and emits a JSON line over USB serial:

```json
{"node":"stm32-alpha","temp":23.4,"light":67}
```

---

## Gateway (Go)

The gateway runs on the machine connected to the STM32 via USB. It reads JSON lines from the serial port and forwards each reading to the Raspberry Pi over HTTP.

### Configuration

Edit `main.go` before building:

```go
config := &serial.Config{Name: "/dev/cu.usbmodem103", Baud: 115200}  // ← your serial port
targetURL := "http://gappi.local:8086/write"                          // ← your Pi hostname/IP
```

**Finding your serial port:**

| OS      | Command                |
|---------|------------------------|
| macOS   | `ls /dev/cu.usbmodem*` |
| Linux   | `ls /dev/ttyACM*`      |
| Windows | Device Manager → Ports |

### Run

```bash
cd gateway
go mod tidy
go run main.go
```

Successful output looks like:

```
Gateway transmitting to: http://gappi.local:8086/write
Shipped: 23.40C
Shipped: 23.50C
```

---

## Receiver (Raspberry Pi)

A minimal Flask server that accepts POST requests from the gateway and appends each reading to a log file.

### Setup

**1. Install dependencies**

```bash
pip3 install flask
mkdir -p ~/telemetry
```

**2. Copy the receiver script**

Place `receiver.py` at `/home/gappi/telemetry/receiver.py`.

**3. Install as a systemd service**

```bash
sudo nano /etc/systemd/system/telemetry.service
```

Paste the contents of `telemetry.service`, then enable and start it:

```bash
sudo systemctl daemon-reload
sudo systemctl enable telemetry
sudo systemctl start telemetry
```

**4. Verify it's running**

```bash
sudo systemctl status telemetry
tail -f ~/telemetry/data.log
```

Data is appended to `~/telemetry/data.log`, one JSON object per line.

---

## Troubleshooting

| Symptom                                  | Likely cause        | Fix                                                      |
|------------------------------------------|---------------------|----------------------------------------------------------|
| OLED stays blank                         | Wrong I²C address   | Try `0x3D`; run an I²C scanner sketch                    |
| Gateway exits immediately                | Wrong serial port   | Check port name with `ls /dev/cu.*` or `ls /dev/ttyACM*` |
| Gateway logs `Failed to ship data`       | Pi unreachable      | Ping `gappi.local`; check that the service is running    |
| Temperature reads 0.0 or 50.0 constantly | Sensor wiring issue | Check pull-down resistor and ADC pin connection          |
| No data in `data.log`                    | Service not started | Run `sudo systemctl status telemetry`                    |