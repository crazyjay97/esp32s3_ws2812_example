# ESP32-S3 WS2812 Matrix Example

PlatformIO example for an ESP32-S3 N32R16V board driving a 16 x 16 WS2812 matrix on GPIO40 with FastLED.

## Hardware

- Board: ESP32-S3 N32R16V
- LED matrix: 16 x 16 WS2812
- Data pin: GPIO40
- Power: external 5V supply recommended
- Ground: ESP32-S3 GND and LED power GND must be connected

## Build

```sh
pio run
```

## Upload

```sh
pio run -t upload
```

## Monitor

```sh
pio device monitor
```

The project uses a 32MB flash partition table and OPI memory settings suitable for the tested ESP32-S3 N32R16V board.
