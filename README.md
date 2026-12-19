# SonarLock

An Arduino ultrasonic radar with target lock, sonar-style audio feedback, an LED proximity bar and a browser-based radar screen.

<img src="docs/scan.png" alt="SonarLock radar screen" width="850">

<sub>Radar screen in demo mode.</sub>

## Overview

An HC-SR04 ultrasonic sensor mounted on a servo sweeps a 150° arc. When an object enters the configured range, the sweep stops and the sensor locks onto it. While locked, a buzzer pings faster as the object gets closer and six LEDs show the distance. When the object leaves, the lock is released and scanning continues.

The radar screen runs in the browser (Chrome/Edge) using the Web Serial API, so no extra software is needed. Settings can be changed from the screen while the Arduino is running.

<img src="docs/lock.png" alt="SonarLock target locked" width="850">

## Features

- Sweeping scan between 15° and 165°
- Target lock: the sensor holds still on a detected object and releases it when it is gone or after a set time
- Double-ping confirmation and a minimum delay between pings to filter out false echoes
- Buzzer feedback that gets faster and higher-pitched as the target gets closer
- LED proximity bar (2 green, 2 yellow, 2 red), with thresholds that scale with the range setting
- Browser radar screen with a settings panel: range, sweep step, step delay, reaction time, target lock on/off and lock duration
- On/off control from the browser
- Settings saved in the browser and sent to the board on connect
- Demo mode to try the interface without hardware

## Hardware

| Part | Qty |
|---|---|
| Arduino Uno (or compatible) | 1 |
| HC-SR04 ultrasonic sensor | 1 |
| SG90 servo | 1 |
| Buzzer | 1 |
| LEDs (2 green, 2 yellow, 2 red) | 6 |
| 220 Ω resistors | 6 |
| Breadboard and jumper wires (female–male for the sensor) | – |

## Wiring

| Component | Pin | Arduino |
|---|---|---|
| HC-SR04 | VCC / GND | 5V / GND |
| | Trig / Echo | D7 / D8 |
| Servo | Brown / Red | GND / 5V |
| | Orange (signal) | D9 |
| Buzzer | + / − | D10 / GND |
| LEDs (each through 220 Ω to GND) | Green 1 / 2 | D2 / D3 |
| | Yellow 1 / 2 | D4 / D5 |
| | Red 1 / 2 | D6 / D11 |

Note: check the pin labels on your HC-SR04. On some modules the order is Gnd, Echo, Trig, Vcc.

## Usage

1. Open `sonarlock/sonarlock.ino` in the Arduino IDE and upload it (uses the built-in `Servo` library).
2. Close the Serial Monitor.
3. Open `web/index.html` in Chrome or Edge, click **Arduino'ya bağlan** and select the port.

## How it works

1. **Scan:** the servo moves step by step; a detection only counts if two pings agree.
2. **Lock:** the first confirmed detection within range stops the sweep.
3. **Hold:** the sensor stays still while the target keeps responding. A few missed echoes are tolerated.
4. **Release:** after several consecutive misses the lock is dropped and scanning resumes.
5. **Cooldown:** if the lock ends because the lock duration ran out, that area is ignored for a few seconds so the radar doesn't stay on a static object.

### Serial protocol

Arduino to browser:

```
angle,distance        e.g. 87,23 (distance -1 = nothing detected)
DURUM,0|1             system off/on
KILIT,1,<angle>       target locked
KILIT,0               lock released
AYAR,...              current settings
```

Browser to Arduino (newline-terminated):

| Command | Meaning |
|---|---|
| `0` / `1` | System off / on |
| `A<n>` | Sweep step (degrees) |
| `B<n>` | Delay per step (ms) |
| `M<n>` | Range (cm) |
| `T<n>` | Reaction hold time (ms) |
| `K0` / `K1` | Target lock off / on |
| `S<n>` | Max lock time (ms) |

## Problems I ran into

- **Board lost power on first connection.** The sensor was wired with reversed polarity because I assumed the wrong pin order. Rewiring according to the module's labels fixed it.
- **False detections.** Pinging too often made late echoes from the previous ping look like new objects. Adding a minimum 50 ms gap between pings and requiring two matching pings solved most of it.
- **Alarm continued after the object was gone.** The first version kept detections per angle until the sweep came back. It now reacts only to the current reading with a short hold time.
- **Unstable tracking.** I tried making the sensor search around a moving target, but measurements taken right after servo movement were unreliable. The final version holds still while locked and lets the sweep find the target again.

## Limitations

The HC-SR04 works best with flat, hard surfaces. People and clothing reflect ultrasound poorly, especially beyond about 1 m, so detecting and tracking people is approximate.

## Possible improvements

- Event log with CSV export
- RFID card to turn the system on/off
- Light sensor for automatic activation
- ESP32 version with notifications
- Laser distance sensor (e.g. VL53L1X) for more precise tracking

## License

MIT
