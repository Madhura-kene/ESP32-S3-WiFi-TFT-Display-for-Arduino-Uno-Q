# ESP32-S3 WiFi Display for Arduino Uno Q

A wireless secondary display built using an ESP32-S3 and a 1.8-inch ST7735 TFT. The project transforms a small TFT screen into a wireless system monitor, terminal, and image display for the Arduino Uno Q.

Using WiFi, the Arduino Uno Q (Linux) sends system statistics, text messages, and RGB565 image data to the ESP32-S3, which renders the information on the TFT display.

## Features

- **System Dashboard:** Displays CPU usage, RAM usage, temperature, and IP address.
- **Terminal Mode:** Receives and displays text messages over HTTP.
- **Image Mode:** Transfers RGB565 image data over TCP.
- **Live Monitor:** Captures the Uno Q desktop and streams changed screen rows wirelessly.
- **Partial Frame Updates:** Transmits only modified rows to reduce unnecessary data transfer.
- **Automatic WiFi Connection:** Connects to an existing WiFi network with SoftAP fallback.
- **Persistent TCP Streaming:** Maintains a connection for continuous monitor updates.

## Hardware Requirements

| Component | Description |
|---|---|
| ESP32-S3 | Development board |
| TFT Display | 1.8-inch ST7735, 128x160 |
| Arduino Uno Q | Linux-based computing board |
| Jumper Wires | Connections |
| USB Cable | Programming and power |

## Circuit Connections

### ESP32-S3 to ST7735 TFT

| TFT Pin | ESP32-S3 GPIO |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SCK | GPIO 12 |
| SDA / MOSI | GPIO 11 |
| RES / RESET | GPIO 14 |
| A0 / DC | GPIO 9 |
| CS | GPIO 10 |
| BL | 3.3V |

## Technologies Used

- ESP32-S3
- Arduino Uno Q
- C++ and Python
- Arduino IDE
- WiFi
- HTTP and TCP/IP
- SPI Communication
- RGB565 Color Format
- Adafruit GFX
- Adafruit ST7735
- Python Pillow

## Software Setup

### 1. ESP32-S3 Setup

Install the following Arduino libraries:

- Adafruit GFX Library
- Adafruit ST7735 and ST7789 Library

Select the board:

```text
ESP32S3 Dev Module
```

Configure your WiFi credentials in the ESP32 sketch:

```cpp
const char* HOME_SSID = "YOUR_WIFI_NAME";
const char* HOME_PASS = "YOUR_WIFI_PASSWORD";
```

Upload the firmware to the ESP32-S3.

Once connected, the TFT displays its IP address.

If WiFi connection fails within 15 seconds, the ESP32-S3 creates a fallback access point:

```text
SSID: Madhura-Screen
Password: vinebound
```

The Arduino Uno Q must connect to the same network or the fallback access point to communicate with the display.

### 2. Arduino Uno Q Setup

Transfer `unoq_sender.py` to the Arduino Uno Q.

Install Python dependencies:

```bash
sudo apt update
sudo apt install python3 python3-pip
pip install pillow
```

If the installed Linux environment uses externally managed Python packages, use a virtual environment instead.

Update the ESP32-S3 IP address inside the Python script:

```python
SCREEN_IP = "YOUR_ESP32_IP_ADDRESS"
```

Example:

```python
SCREEN_IP = "192.168.1.100"
```

## Operating Modes

### 1. System Statistics Dashboard

Run:

```bash
python3 unoq_sender.py stats
```

The Python script collects:

- CPU load-based usage estimate from Linux load average.
- RAM utilization using `/proc/meminfo`.
- Temperature from the Linux thermal zone.
- ESP32-S3 IP address.

Statistics are transmitted every 2 seconds using HTTP POST requests.

The TFT displays:

```text
UNO Q

CPU 45%
RAM 62%
TMP 48C

192.168.1.10
```

Note: CPU utilization is an estimate based on system load average, not a direct measurement of CPU utilization. Temperature displays zero if the thermal sensor is unavailable.

### 2. Terminal Mode

Run:

```bash
python3 unoq_sender.py text "Hello from Uno Q"
```

The Python sender transmits plain text through:

```http
POST /text
```

The ESP32-S3 displays the received message in green text.

The current firmware displays up to 400 characters.

### 3. Image Mode

Run:

```bash
python3 unoq_sender.py image photo.jpg
```

The Python script uses Pillow to:

1. Open the image.
2. Convert it to RGB.
3. Resize it to 160x128 pixels.
4. Convert pixels into RGB565 format.
5. Transmit the pixel data through TCP port 8080.

**Important:** The current Python `image` function sends raw pixel data without the 4-byte header required by the ESP32 receiver. Therefore, this command is not compatible with the current receiver implementation until the sender is updated to include the frame header.

### 4. Live Desktop Monitor

Run:

```bash
python3 unoq_sender.py monitor
```

This mode turns the TFT into a miniature wireless desktop monitor.

The Python script:

1. Captures the Uno Q desktop using Pillow's `ImageGrab`.
2. Resizes the screenshot to 160x128.
3. Converts the image into RGB565.
4. Compares the current frame with the previous frame.
5. Identifies modified rows.
6. Groups consecutive changed rows into blocks.
7. Sends only changed blocks through a persistent TCP connection.

The sender also calculates and prints the approximate frame rate.

Example terminal output:

```text
12.4 FPS
14.2 FPS
13.8 FPS
```

Actual performance depends on network conditions and processing speed.

This mode requires an accessible graphical desktop session for screen capture.

## Communication Architecture

```text
             Arduino Uno Q
              Linux System
                   |
          Python Sender Script
                   |
               WiFi LAN
                   |
               ESP32-S3
                   |
          +--------+--------+
          |                 |
       HTTP Server       TCP Server
        Port 80          Port 8080
          |                 |
     +----+----+       RGB565 Frames
     |         |             |
   /stats    /text        /monitor
     |         |             |
     +---------+-------------+
                   |
              ST7735 TFT
               160x128
```

## Communication Protocol

### HTTP Communication

| Endpoint | Method | Purpose |
|---|---|---|
| `/stats` | POST | System statistics |
| `/text` | POST | Terminal messages |

Statistics are passed as URL query parameters.

Example:

```http
POST /stats?cpu=45&ram=62&temp=48&ip=192.168.1.10
```

Text is transmitted as a plain-text request body.

### TCP Image Communication

The ESP32-S3 listens on port `8080`.

The live monitor sends packets containing a 4-byte header followed by RGB565 pixel data.

| Field | Size | Description |
|---|---|---|
| Y Start | 1 byte | Starting row |
| Height | 1 byte | Number of rows |
| Length | 2 bytes | Pixel data size, little-endian |
| Pixel Data | Variable | RGB565 pixels |

A complete 160x128 frame contains:

```text
160 x 128 x 2 = 40,960 bytes
```

The live monitor sends only changed row blocks instead of transmitting the complete frame every time.

## Project Structure

```text
ESP32-UnoQ-WiFi-Display/
|
|-- esp32_display/
|   |-- esp32_display.ino
|
|-- unoq_sender.py
|
|-- README.md
```

## Future Improvements

- Fix raw image transmission compatibility.
- Add automatic display mode switching.
- Improve CPU utilization measurement.
- Add terminal scrolling and formatting.
- Implement image compression.
- Add customizable dashboard layouts.
- Improve frame synchronization and error handling.
- Add configurable refresh rates.
- Implement wireless screen mirroring optimization.

## Project Objective

The objective is to create a compact wireless secondary display for the Arduino Uno Q using an ESP32-S3 and an ST7735 TFT.

By combining embedded systems, Linux-based monitoring, wireless networking, and SPI display interfacing, the project explores how a low-cost microcontroller can act as a wireless display endpoint for a Linux-based computing platform.

## Author

**Madhura Kene**

Electronics and Computer Engineering

GitHub: https://github.com/Madhura-kene
