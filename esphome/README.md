# Washer vibration sensor (ESPHome)

Detects when the washing machine is running, without being fooled by the quiet
phases mid-cycle (fill, soak, drain before spin).

| File | What it is |
|---|---|
| `washer-sensor.yaml` | ESPHome firmware config |
| `dashboard.yaml` | Home Assistant dashboard for live readings and tuning |

## Hardware

* Seeed Studio XIAO ESP32-C6
* Adafruit LSM303DLHC breakout (only the accelerometer is used)

### ESPHome support (checked Dec 2026)

* **ESP32-C6:** fully supported (ESP-IDF framework). The config targets
  `esp32-c6-devkitc-1` with `variant: esp32c6`, which is what the Device Builder
  uses for the XIAO C6 too. Validated with ESPHome 2026.11.3 (`esphome config`
  passes). Not yet compiled or flashed on real hardware.
* **LSM303DLHC:** ESPHome has **no native component** for it. The config drives
  the accelerometer directly with the generic `i2c_device` component and two short
  lambdas (init registers, then read X/Y/Z). No external component needed.
* The same registers work on the **LSM303AGR** (Adafruit's current LSM303 board)
  and the **LIS3DH** (which the old PlatformIO code in this repo used). For a LIS3DH
  set `address: 0x18` (or `0x19` if its SDO/SA0 pin is pulled high).
* If you'd rather use a sensor with a native ESPHome component, an MPU6050 or
  BMI160 would also work, but there's no need to switch.

## Wiring

| LSM303DLHC breakout | XIAO ESP32-C6 |
|---|---|
| VIN | 3V3 |
| GND | GND |
| SDA | D4 (GPIO22) |
| SCL | D5 (GPIO23) |

Leave the other pins (3Vo, LRDY, LIN1, LIN2) unconnected. The Adafruit board has its
own I2C pull-ups. On boot the log should show the I2C scan finding `0x19` (accel) and
`0x1E` (magnetometer).

### Mounting

* **Rigidly** fix the sensor to the cabinet, ideally the top panel or a side panel
  near the top. Hot glue, VHB tape or a screw-down case all work. Velcro or a loose
  box damps the vibration you're trying to measure.
* Orientation doesn't matter, because the firmware subtracts gravity.
* Keep the ESP clear of water and power it from a USB supply.

## How detection works

Every second the firmware computes the **RMS vibration** (in mg, gravity removed).

* **Starting:** each second above the *start threshold* adds 1 to a counter, each
  truly quiet second (below the *stop threshold*) takes 0.5 off. When the counter
  reaches *start delay*, the washer is **Running**. This tolerates the stop-start
  tumbling of a wash.
* **Stopping:** while running, it only switches to **Idle** after *stop delay*
  minutes of **continuous** quiet (below the stop threshold). Any vibration resets
  that timer. This is what rides through the drain and soak phases.
* Using two thresholds (start above stop) gives hysteresis, so readings that hover
  near one line don't make it flicker.

All four values are `number` entities in HA, saved on the ESP, and take effect
immediately. The defaults (start 40 mg, stop 15 mg, start delay 30 s, stop delay
5 min) are **guesses** until you've measured your machine.

## Tuning with the dashboard

1. Add `washer_api_key`, `washer_ota_password`, `wifi_ssid` and `wifi_password`
   to your ESPHome `secrets.yaml`, flash, and adopt the device in HA.
2. Paste `dashboard.yaml` into a new dashboard (instructions at the top of the
   file). If your entity IDs don't start with `washer_`, find/replace.
3. **Find the idle floor:** washer off, turn on *Live tuning mode*, press *Reset
   calibration stats*, wait 10 minutes. Note *Max RMS since reset*. Also try
   walking past and closing a nearby door, so those don't count as a start.
4. **Find the running level:** reset stats and run a normal wash. Watch the
   live graph during agitation and the *Whole cycle* graph afterwards.
5. **Set thresholds:** stop threshold comfortably above the idle max (the markdown
   card suggests 1.5×), start threshold clearly above that but below typical
   agitation.
6. **Set the stop delay:** on the *Quiet gaps* graph, find the longest quiet
   stretch during a cycle (often the soak or drain before spin). Set stop delay to
   that plus a minute or two. Try a long program once too.
7. Turn *Live tuning mode* off when done. It then reports every 10 s, which keeps
   the HA database small.

## Using it in automations

Trigger on `binary_sensor.washer_running` going from `on` to `off` to get a
"washing done" notification. The *Force idle* button resets the state if it ever
gets stuck.
