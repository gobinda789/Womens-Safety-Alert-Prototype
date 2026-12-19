# Design and Prototype of a Multi-Stage Emergency Alert System for Women's Safety

> **Status:** working hardware prototype with a local alert interface. Cloud database, push notifications, real GPS and GSM fallback are in the design stage. Evaluation is in progress. No performance results are claimed yet.

![System architecture](docs/system_architecture.svg)
![Project](docs/images/circuit.jpeg)

## Abstract

In an emergency, the time and attention needed to unlock a phone, find a contact and speak can be the main barrier to asking for help. This work investigates a minimal-interaction alternative: a small wearable ESP32 node that raises an alert with a single deliberate action, gives the user haptic confirmation that someone has responded, and escalates automatically to a higher stage if no one does. The repository contains the prototype firmware, circuit and system design, a test plan and the planned extensions. The aim is to study how quickly and reliably an alert reaches a person who responds, and how false alarms can be handled without delaying real ones.

## 1. Problem and motivation

Common alert methods (calling, messaging, opening a safety app) share three weaknesses in a stressful situation:

1. They need the phone to be reachable, unlocked and operated with fine motor control.
2. They give the sender no confirmation that anyone has seen the alert.
3. They have no fallback if the first contact does not respond.

## 2. Research questions

| # | Question |
|---|---|
| RQ1 | How quickly does an alert reach trusted contacts after the trigger? |
| RQ2 | Does a haptic "help is coming" confirmation make the alert more useful to the user? |
| RQ3 | Does automatic escalation cover the cases where contacts do not respond? |
| RQ4 | How can false alarms be cancelled without slowing real alerts? |

## 3. System design

Three layers, with the escalation logic in the middle:

| Layer | Role | Status |
|---|---|---|
| Trigger | ESP32 node with push button, vibration motor and buzzers | Implemented |
| Alert | ESP32 acts as a Wi-Fi access point and serves a local web interface to contact phones | Implemented |
| Escalation | Stage 1 (two contacts) to Stage 2 (police / control center view) | Implemented |
| Safeguards | 10 s cancel window, live timer, "Cannot help" handling | Implemented |
| Cloud | Real-time database for alert state and history | Planned |
| Notifications | Push notifications to phones off the local network | Planned |
| Sensing | GPS location, GSM/SMS fallback, IMU fall detection | Planned |

### Alert state flow

![Alert flow](docs/alert_flow.svg)

| Trigger | Result |
|---|---|
| Button held 2 s (no alert active) | Stage 1: alert sent, 1 vibration pulse, contact phones turn red with location and timer |
| Short press within 10 s of the alert | Cancelled as a false alarm, 1 long pulse |
| A contact taps "I am coming" | Device vibrates 2 pulses |
| No "coming" reply in 60 s | Stage 2, 3 short pulses |
| Both contacts tap "Cannot help" | Stage 2 immediately |
| Short press after the 10 s window | Stage 2 (manual escalation) |

## 4. Hardware

![Circuit diagram](docs/circuit_diagram.svg)

### Bill of materials

| Component | Qty | Purpose |
|---|---|---|
| ESP32 DevKit | 1 | Controller, Wi-Fi access point, web server |
| Push button | 1 | Alert trigger (GPIO 4, `INPUT_PULLUP`) |
| Coin vibration motor | 1 | Haptic feedback |
| NPN transistor (BC547 or 2N2222) | 1 | Switches the motor (the GPIO cannot supply its current) |
| Resistor 1 kΩ | 1 | Transistor base current limit |
| Diode 1N4007 | 1 | Flyback protection across the motor |
| Active buzzer | 2 | Audible status (alert sent, help coming) |
| USB power bank or cable | 1 | 5 V supply for the prototype |
| Android phones | 3 | Contact 1, Contact 2, Police / Control Center view |
| Cardboard city model (optional) | 1 | Demonstration of the full alert path |

### Pin map

| ESP32 pin | Connected to |
|---|---|
| GPIO 4 | Push button to GND |
| GPIO 18 | 1 kΩ then transistor base (motor driver) |
| GPIO 19 | Buzzer 1 (+), buzzer (-) to GND |
| GPIO 21 | Buzzer 2 (+), buzzer (-) to GND |
| 3V3 | Motor (+) and diode cathode (band) |
| GND | Button, transistor emitter, buzzer (-), common ground |

### Design decisions

- **Transistor driver for the motor.** A coin motor draws roughly 60-100 mA, more than a GPIO pin should supply.
- **Flyback diode.** The motor is an inductive load. The diode protects the transistor and reduces supply noise that could reset the ESP32 mid-alert.
- **Power.** During testing, powering the board from a 3.7 V cell directly into VIN caused brown-out resets, since the on-board regulator needs about 4.5-5 V. The prototype therefore runs from USB. A battery version needs a boost converter (planned).

## 5. Firmware and interface

Firmware: [`firmware/panic_alert/panic_alert.ino`](firmware/panic_alert/panic_alert.ino) (Arduino core for ESP32, `WiFi.h` and `WebServer.h`).

Contact phones join the Wi-Fi network `PanicDevice` and open a page in the browser:

| URL | View |
|---|---|
| `192.168.4.1/contact1` | Contact 1 ("Your daughter needs help!") |
| `192.168.4.1/contact2` | Contact 2 ("Your sister needs help!") |
| `192.168.4.1/police` | Stage 2 dispatch view |

Pages poll `/status` once per second. Endpoints:

| Endpoint | Purpose |
|---|---|
| `/status` | JSON: `alert`, `stage`, `cancel`, `t` (seconds since alert), `r1`, `r2`, `loc` |
| `/coming?c=1\|2` | Contact accepts |
| `/cannot?c=1\|2` | Contact declines |
| `/reset` | Return to idle |

Location in this prototype is **simulated**: each alert picks one of 10 preset places in Kathmandu. This stands in for the GPS module.

### Planned cloud schema (design)

| Key | Value | Meaning |
|---|---|---|
| `alert` | 0 / 1 | Panic active |
| `stage` | 1 / 2 | Current stage |
| `location` | text | Location of user |
| `time` | text | Time of alert |
| `response1`, `response2` | none / coming / cannot | Contact replies |

## 6. Implementation status

| Component | Status |
|---|---|
| Button, motor and buzzer hardware | Built, bench-tested |
| Local web interface, two contact views and police view | Implemented |
| Stage 1 / Stage 2 logic, "Cannot help" handling, cancel window, timer | Implemented |
| Simulated location | Implemented (placeholder for GPS) |
| Cloud database and push notifications | Design only |
| GPS, GSM, fall detection | Design only |
| Battery power with boost converter | Design only |

## 7. Evaluation plan

The measurements below are planned. The results column is empty until trials are run. A log template is in [`docs/test_log_template.csv`](docs/test_log_template.csv).

| Metric | Method | Trials | Result |
|---|---|---|---|
| Alert latency (RQ1) | Record button and phone screen on video (60 fps), count frames from press-complete to red screen | 10 | TBD |
| Confirmation time (RQ2) | Time from "I am coming" tap to motor vibration | 10 | TBD |
| Escalation correctness (RQ3) | Check Stage 2 fires for no reply, both decline, manual press | 5 each | TBD |
| Cancel reliability (RQ4) | Short press within 10 s at varied times | 10 | TBD |
| Wi-Fi range | Distance at which the phone page stops updating | 3 | TBD |

Report each timing metric as mean and standard deviation, with the test conditions (distance, phones used, obstacles).

## 8. Limitations and safety considerations

- **Not a replacement for official emergency services.** In an emergency, call your local emergency number (Nepal Police: 100).
- Location is simulated and the alert reaches only phones connected to the device's own Wi-Fi network.
- The web endpoints have no authentication or encryption. Anyone on the access point can read status or call `/reset`. This is acceptable for a bench prototype but not for deployment.
- Status is polled once per second, so display latency can add up to about one second.
- Pulses and beeps use blocking delays in the firmware, which briefly pause button handling.
- The device has not been tested in real emergencies or with real users.
- Location data is sensitive. A deployed version needs consent, secure storage and a clear retention policy.

## 9. Future work

1. Cloud database and push notifications, so alerts reach contacts anywhere.
2. NEO-6M GPS module for real location, with a map link.
3. SIM800L / SIM7600 GSM module for SMS when there is no Wi-Fi.
4. MPU6050 accelerometer for fall or shake detection.
5. Authentication and encrypted transport.
6. Rechargeable battery with boost converter and low-battery warning.
7. Alert history log and a proper police dashboard.
8. Small usability study with volunteer testers.

## 10. Related work

A literature review of smartphone SOS apps, dedicated wearable panic buttons and GSM-based alert devices is in progress and will be added here with citations.

## 11. Getting started

1. Install the Arduino IDE and the ESP32 board package.
2. Wire the circuit as in the diagram. Test each part with the sketches in [`firmware/tests/`](firmware/tests): button, buzzers, then motor.
3. Open `firmware/panic_alert/panic_alert.ino`, select your ESP32 board and port, and upload.
4. Power the board over USB. Connect two phones to Wi-Fi `PanicDevice` (default password `12345678`, change it in the code) and open the contact URLs above.
5. Tap "Enable sound" on each phone, then hold the button for 2 seconds.

## 12. Repository structure

```
firmware/
  panic_alert/panic_alert.ino      main firmware
  tests/                           button, buzzer and motor test sketches
docs/
  system_architecture.svg
  circuit_diagram.svg
  alert_flow.svg
  test_log_template.csv
```

## License

MIT. See [LICENSE](LICENSE).
