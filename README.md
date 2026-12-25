# ESP32-S3 WiFi Display for Arduino Uno Q

A WiFi-based TFT display system built using the ESP32-S3 and a 1.8-inch ST7735 TFT display. It acts as a wireless secondary display for the Arduino Uno Q, receiving system statistics, terminal text, and raw RGB565 image frames over WiFi.

The project provides three display modes on a single screen:

- **System Dashboard:** Displays CPU usage, RAM usage, temperature, and IP address.
- **Terminal Mode:** Displays text messages sent over HTTP.
- **Image Mode:** Receives and renders RGB565 image frames through a TCP connection.

## Features

- Wireless communication between ESP32-S3 and Arduino Uno Q.
- Real-time system statistics display.
- HTTP-based text transmission.
- TCP-based image frame streaming.
- RGB565 image rendering.
- Automatic WiFi connection with SoftAP fallback.
- Displays the ESP32-S3 IP address for easy connectivity.
- Landscape display orientation.
- Lightweight communication protocol.

## Hardware Requirements

| Component | Description |
|---|---|
| ESP32-S3 | Development board |
| TFT Display | 1.8-inch ST7735, 128x160 |
| Arduino Uno Q | Linux-based computing board |
| Jumper Wires | For connections |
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
| BL / Backlight | 3.3V |

**Note:** The display uses SPI communication. Make sure the display voltage is compatible with the ESP32-S3.

## Software Requirements

### Arduino IDE

Install the following libraries through the Arduino IDE Library Manager:

1. Adafruit GFX Library
2. Adafruit ST7735 and ST7789 Library

The following libraries are included with the ESP32 Arduino framework:

- SPI
- WiFi
- WebServer

### Board Configuration

Select the following board configuration:

- Board: ESP32S3 Dev Module
- Flash Mode: Appropriate for your ESP32-S3 board
- USB CDC On Boot: Enabled if required by your board
- Upload Speed: According to your board's capabilities

## WiFi Configuration

Update the WiFi credentials in the ESP32-S3 sketch:

```cpp
const char* HOME_SSID = "YOUR_WIFI_NAME";
const char* HOME_PASS = "YOUR_WIFI_PASSWORD";
```

The ESP32-S3 first attempts to connect to the configured WiFi network.

If the connection fails within 15 seconds, it creates its own WiFi access point:

```text
SSID: Madhura-Screen
Password: vinebound
```

After connecting, the TFT displays the ESP32-S3 IP address.

The Arduino Uno Q must be able to communicate with the ESP32-S3 over the same network, or through the ESP32-S3 access point.

## Communication Architecture

```text
       Arduino Uno Q
       (Linux System)
              |
       WiFi Communication
              |
       ESP32-S3 Server
              |
       +------+------+
       |             |
    HTTP Server   TCP Server
     Port 80       Port 8080
       |             |
   +---+---+      RGB565 Frames
   |       |           |
 /stats  /text         |
   |       |           |
   +-------+-----------+
              |
        ST7735 TFT
        128 x 160
```

## API Endpoints

The ESP32-S3 runs an HTTP server on port `80` and a TCP server on port `8080`.

### 1. System Statistics Dashboard

**Endpoint:**

```http
POST /stats?cpu=45&ram=62&temp=48&ip=192.168.1.10
```

Displays the following information:

- CPU: CPU utilization percentage.
- RAM: Memory utilization percentage.
- TMP: System temperature in Celsius.
- IP: Arduino Uno Q IP address.

Example using Python:

```python
import requests

ESP32_IP = "192.168.1.100"

url = f"http://{ESP32_IP}/stats"

params = {
    "cpu": 45,
    "ram": 62,
    "temp": 48,
    "ip": "192.168.1.10"
}

response = requests.post(url, params=params)

print(response.text)
```

Expected response:

```text
ok
```

### 2. Terminal Text Mode

**Endpoint:**

```http
POST /text
```

The request body contains plain text that will be displayed on the TFT.

Example using Python:

```python
import requests

ESP32_IP = "192.168.1.100"

url = f"http://{ESP32_IP}/text"

message = """UNO Q TERMINAL
System initialized
WiFi connected
Services running
"""

response = requests.post(
    url,
    data=message,
    headers={"Content-Type": "text/plain"}
)

print(response.text)
```

The ESP32-S3 displays up to the first 400 characters received.

### 3. Image Frame Streaming

Image transmission uses a raw TCP connection on port `8080`.

**Protocol:**

Each transmitted frame packet contains a 4-byte header followed by RGB565 pixel data.

| Header Field | Size | Description |
|---|---:|---|
| Y Start | 1 byte | Starting vertical position |
| Height | 1 byte | Number of image rows |
| Length | 2 bytes | Pixel data length, little-endian |
| Pixel Data | Variable | RGB565 image data |

The display supports a resolution of 160x128 in landscape orientation.

**RGB565 Format:**

Each pixel uses 16 bits:

- 5 bits for red.
- 6 bits for green.
- 5 bits for blue.

A complete 160x128 frame requires:

```text
160 x 128 x 2 = 40,960 bytes
```

The image data is transmitted row by row.

The ESP32-S3 receives the pixel data and renders it using:

```cpp
tft.drawRGBBitmap(0, y, (uint16_t*)frameBuf, 160, h);
```

## Display Modes

| Mode | Communication | Function |
|---|---|---|
| Dashboard | HTTP POST | System statistics |
| Terminal | HTTP POST | Text output |
| Image | TCP | RGB565 image frames |

Each incoming request updates the display with its corresponding content.

## Project Configuration

Important display settings:

```cpp
#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 14
```

SPI configuration:

```cpp
SPI.begin(12, -1, 11, TFT_CS);
```

Display initialization:

```cpp
tft.initR(INITR_BLACKTAB);
tft.setRotation(1);
tft.setSPISpeed(40000000);
```

If the display shows incorrect colors, try changing the initialization setting:

```cpp
INITR_BLACKTAB
INITR_GREENTAB
INITR_REDTAB
```

The correct setting depends on the ST7735 display module.

## Important Notes

- Both devices must have network connectivity to communicate.
- Use the ESP32-S3 IP address when sending HTTP or TCP requests.
- The Arduino Uno Q IP address is displayed as dashboard information.
- The ESP32-S3 SoftAP fallback creates a separate network. The Uno Q must connect to it to communicate directly.
- Image data must use the expected RGB565 format.
- The current image receiver expects a frame packet with a 4-byte header.
- The current implementation uses a fixed-size frame buffer.
- The display dimensions and image packet dimensions must match.

## Future Improvements

- Automatic system monitoring from Arduino Uno Q.
- Live CPU, RAM, and temperature updates.
- Scrolling terminal output.
- Custom dashboard layouts.
- Network connection status indicator.
- Image compression for faster transmission.
- Multiple dashboard themes.
- Real-time graphical system monitoring.
- Automatic display mode switching.

## Project Objective

The objective of this project is to build a compact wireless secondary display for the Arduino Uno Q using an ESP32-S3 and an ST7735 TFT.

Instead of relying on a traditional monitor, the system uses lightweight HTTP and TCP communication to transfer system information, text, and image data to a small embedded display.

The project combines embedded systems, wireless networking, SPI display interfacing, Linux system monitoring, and data communication.

## Technologies Used

- ESP32-S3
- Arduino Uno Q
- Arduino IDE
- C++
- Python
- WiFi
- HTTP
- TCP/IP
- SPI
- RGB565
- Adafruit GFX
- ST7735 TFT



Electronics and Computer Engineering

GitHub: [Madhura-kene](https://github.com/Madhura-kene)
