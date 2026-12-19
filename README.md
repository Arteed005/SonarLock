<div align="center">

# 📡 SonarLock

### A $15 Arduino radar that **scans, locks on and refuses to let go.**

*Ultrasonic sweep • target lock • submarine-style sonar ping • LED threat bar • live radar screen in your browser*

![Arduino](https://img.shields.io/badge/Arduino-Uno-00979D?logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-firmware-00599C?logo=cplusplus&logoColor=white)
![JavaScript](https://img.shields.io/badge/JavaScript-Web%20Serial-F7DF1E?logo=javascript&logoColor=black)
![No install](https://img.shields.io/badge/install-none-39ff6a)
![License](https://img.shields.io/badge/license-MIT-blue)

<img src="docs/scan.png" alt="SonarLock radar screen scanning" width="900">

<sub>Radar screen in demo mode: sweeping, with contacts fading out like a real phosphor display.</sub>

</div>

---

## 🎯 What it does

Point it at a room and SonarLock starts **sweeping a 150° arc**. The moment something enters range:

1. 🔒 **The sweep stops and the head locks onto the target** and holds perfectly still.
2. 🔊 **The sonar ping speeds up and climbs in pitch** as the target gets closer, like a submarine closing in.
3. 🚦 **The LED bar fills up** from green to yellow to red.
4. 🖥️ **The browser screen flashes `HEDEF KİLİTLENDİ`** (TARGET LOCKED) with a pulsing crosshair, angle and distance.
5. 🔁 **The target leaves and the lock drops.** The sweep picks it back up on the next pass.

<div align="center">
<img src="docs/lock.png" alt="SonarLock target locked" width="900">

<sub>Target locked at 100°, 22 cm.</sub>
</div>

> 🎬 *Hardware demo video coming soon:* `docs/demo.gif`

---

## ✨ Features

| | |
|---|---|
| 📡 **Sweeping radar** | HC-SR04 ultrasonic sensor on an SG90 servo, 15°–165° |
| 🔒 **Target lock** | Stops on contact, holds still, tolerates missed echoes, auto-releases |
| 👻 **Ghost-echo filter** | Minimum ping spacing + double-ping confirmation kills phantom contacts |
| 🔊 **Sonar audio** | Calm ping when clear; faster and higher-pitched as targets close in |
| 🚦 **LED threat bar** | 2 green → 2 yellow → 2 red, thresholds scale with range |
| 🖥️ **Browser radar screen** | Pure HTML + JS over the **Web Serial API**. No install, no server, no app |
| 🎛️ **Live control panel** | Range, sweep step, step delay, reaction time, lock on/off, lock duration. Changes apply to the Arduino **instantly** |
| 💾 **Remembers your settings** | Saved in the browser, pushed to the board on every connect |
| ⏻ **Remote on/off** | Arm or disarm from the browser |
| 🧪 **Demo mode** | Try the interface without any hardware |

---

## 🧠 How it thinks

```mermaid
stateDiagram-v2
    [*] --> Scanning
    Scanning --> Scanning: nothing in range, next angle
    Scanning --> Locked: 2 matching pings in range
    Locked --> Locked: target still answering, head holds still
    Locked --> Scanning: 4 misses in a row, target gone
    Locked --> Cooldown: max lock time reached
    Cooldown --> Scanning: same area ignored for 3 s
```

---

## 🛠️ Build it

### Parts (≈ $15)

| Part | Qty |
|---|---|
| Arduino Uno (clone is fine) | 1 |
| HC-SR04 ultrasonic sensor | 1 |
| SG90 micro servo | 1 |
| Buzzer | 1 |
| LEDs: 2 green, 2 yellow, 2 red | 6 |
| 220 Ω resistors | 6 |
| Breadboard + jumper wires (incl. female–male for the sensor) | – |

### Wiring

| Component | Pin | Arduino |
|---|---|---|
| **HC-SR04** | VCC / GND | 5V / GND |
| | Trig / Echo | D7 / D8 |
| **Servo** | Brown / Red | GND / 5V |
| | Orange (signal) | D9 |
| **Buzzer** | + / − | D10 / GND |
| **LEDs** (each via 220 Ω to GND) | Green 1 / 2 | D2 / D3 |
| | Yellow 1 / 2 | D4 / D5 |
| | Red 1 / 2 | D6 / D11 |

> ⚠️ **Read the labels on your HC-SR04.** On some boards the pin order is **Gnd, Echo, Trig, Vcc**. Wire it backwards and you short the Uno's 5V supply. I learned this the hard way (see below).

### Run it

1. Open `sonarlock/sonarlock.ino` in the Arduino IDE and upload. It only needs the built-in `Servo` library.
2. Close the Serial Monitor.
3. Open `web/index.html` in **Chrome or Edge**, then click **Arduino'ya bağlan** and choose the port.
4. Hold your hand in front of it. 📡

---

## 🔌 Serial protocol

Arduino → browser, one line per measurement:

```
angle,distance        e.g. 87,23   (distance -1 = nothing)
DURUM,1               system on/off
KILIT,1,87 / KILIT,0  target locked at 87° / lock released
AYAR,...              settings echo
```

Browser → Arduino, newline-terminated:

| Command | Meaning |
|---|---|
| `0` / `1` | Disarm / arm |
| `A<n>` | Sweep step (°) |
| `B<n>` | Delay per step (ms) |
| `M<n>` | Range (cm). LED and sound thresholds scale with it |
| `T<n>` | Reaction hold time (ms) |
| `K0` / `K1` | Target lock off / on |
| `S<n>` | Max lock time (ms) |

---

## 🔥 War stories: what broke and how I fixed it

**1. The board went dark on first power-up.**
The power LED died the instant I plugged in USB. My sensor's pin order was the *reverse* of what I assumed, so 5V was going straight into its ground pin and the Uno's USB protection cut the power. Reading the silkscreen and rewiring from scratch fixed it, and the sensor survived.

**2. Ghosts.**
The radar kept reporting objects in thin air. When pings fire too fast, the previous ping's echo is still bouncing around the room and gets read as a new, close target. Fix: a **hard 50 ms minimum between any two pings** plus **double-ping confirmation**. A contact only counts if two pings agree within a few centimetres.

**3. The alarm that wouldn't stop.**
v1 remembered the closest object at every angle until the beam swept back, which took 8+ seconds. So the alarm kept screaming long after I'd moved away. Switched to reacting to what the beam sees *right now*, with a short configurable hold.

**4. The tracker that went insane.**
I first tried to make the head actively follow a moving target by searching around it: zig-zag (+3°, −3°, +6°, −6°…), then a smarter one-directional search. Both "found" things that weren't there. Pinging right after the servo moves picks up motor noise, vibration and real furniture. With one cheap sensor, the most reliable design turned out to be the simplest one: **hold still while locked, release when the target is gone, and let the confirmed sweep re-acquire it.**

---

## 📏 Honest limitations

The HC-SR04 loves flat, hard surfaces and struggles with people. Clothing absorbs ultrasound, especially beyond ~1 m or at an angle, so tracking a person is approximate. A time-of-flight laser sensor such as the **VL53L1X** would make tracking dramatically sharper.

---

## 🗺️ Roadmap

- [ ] Event log with timestamps and CSV export
- [ ] RFID card to arm/disarm
- [ ] Light sensor for automatic night watch
- [ ] ESP32 version with phone notifications
- [ ] VL53L1X laser sensor for precise tracking
- [ ] Enclosure / 3D-printed housing

---

<div align="center">

**If SonarLock made you go "whoa", drop a ⭐.**

MIT License

</div>
