# Washer vibration sensor (ESPHome)

Detects when the washing machine is running, without being fooled by the quiet
phases mid-cycle (fill, soak, drain before spin).

| File | What it is |
|---|---|
| `washer-sensor.yaml` | ESPHome firmware config |
| `dashboard.yaml` | Home Assistant dashboard for live readings and tuning |

## Hardware

* Waveshare ESP32-S3-Zero (the config's default)
* Adafruit LSM303DLHC breakout (only the accelerometer is used)
* A Seeed XIAO ESP32-C6 also works; see [Other boards](#other-boards)

### ESPHome support (checked Dec 2026)

* **ESP32-S3:** fully supported. The config targets `esp32-s3-devkitc-1`
  (ESP-IDF), which is the right board for the S3-Zero. Flashed and running on a
  S3-Zero with ESPHome 2026.11.1; the I2C scan finds the LSM303.
* **ESP32-C6:** also fully supported (ESP-IDF framework).
* **LSM303DLHC:** ESPHome has **no native component** for it. The config drives
  the accelerometer directly with the generic `i2c_device` component and two short
  lambdas (init registers, then read X/Y/Z). No external component needed.
* The same registers work on the **LSM303AGR** (Adafruit's current LSM303 board)
  and the **LIS3DH** (which the old PlatformIO code in this repo used). For a LIS3DH
  set `address: 0x18` (or `0x19` if its SDO/SA0 pin is pulled high).
* If you'd rather use a sensor with a native ESPHome component, an MPU6050 or
  BMI160 would also work, but there's no need to switch.

## Wiring

| LSM303DLHC breakout | ESP32-S3-Zero |
|---|---|
| VIN | 3V3 |
| GND | GND |
| SDA | GPIO8 |
| SCL | GPIO9 |

Leave the other pins (3Vo, LRDY, LIN1, LIN2) unconnected. The Adafruit board has its
own I2C pull-ups. On boot the log should show the I2C scan finding `0x19` (accel) and
`0x1E` (magnetometer).

### Mounting

* **Rigidly** fix the sensor to the cabinet, ideally the top panel or a side panel
  near the top. Hot glue, VHB tape or a screw-down case all work. Velcro or a loose
  box damps the vibration you're trying to measure.
* Orientation doesn't matter, because the firmware subtracts gravity.
* Keep the ESP clear of water and power it from a USB supply.

### S3-Zero WiFi: "Auth Expired"

The S3-Zero's chip antenna is poorly matched, so at full transmit power it sees
the router at a strong signal but every connect fails with `reason='Auth Expired'`.
The config sets `wifi: output_power: 8.5dB`, which is the usual fix. If it still
won't connect:

* try `output_power: 11dB` or `5dB`;
* add `power_save_mode: none` under `wifi:`;
* check the router isn't WPA3-only, and that 2.4 GHz is on (the ESP can't use 5 GHz);
* last resort: the antenna mod in
  [Elektor's write-up](https://www.elektormagazine.com/news/esp32-s3-zero-antenna-mod).

The `rst:0x15 (USB_UART_CHIP_RESET)` lines in the log are just the board resetting
when the USB serial monitor connects or disconnects. They aren't crashes.

### Other boards

**Seeed XIAO ESP32-C6:** replace the `esp32:` and `i2c:` blocks with the ones
below. The `output_power` line under `wifi:` can come out, because the XIAO's
antenna doesn't need it.

```yaml
esp32:
  board: esp32-c6-devkitc-1
  variant: esp32c6
  flash_size: 4MB
  framework:
    type: esp-idf

# XIAO ESP32-C6: D4 = GPIO22 (SDA), D5 = GPIO23 (SCL)
i2c:
  sda: GPIO22
  scl: GPIO23
  frequency: 400kHz
  scan: true
```

On any other ESP32 board, change the board block and point `sda`/`scl` at its
I2C pins. Nothing else in the config is board specific.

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

## Washer vs dryer, and the laundry log

The dryer touches the washer, so this one sensor feels both. *Running* above
means "something is running". On top of that the firmware tries to say which:

* **Wash cycle** turns on after enough seconds at or above *Washer level*
  (default 18 mg). The washer is jagged and its early wash bursts reach about
  20 to 24 mg, with spin far higher, while dryer bleed-through stays a steady 10
  to 15 mg. It turns off after *Washer timeout* minutes with no washer-like
  minute (3+ seconds above washer level in a minute), or after the normal stop
  delay of full quiet. Its end time is back-dated to the last washer-like
  second, which is the end of the final spin.
* **Dry cycle** turns on after *Dryer confirm time* minutes of steady
  vibration above the start threshold but below washer level, while no wash
  is running. Its start is back-dated to when that vibration began, or to the
  end of the wash if the dryer started straight after. If a "dry" turns jagged
  within 20 minutes it was really the start of a wash, and it is taken back.
* While both machines really run at once, this sensor can only see the washer.
  The dryer's own sensor will fix that later.

The ESP reports estimated times as `sensor.washer_wash_started`,
`..._wash_ended`, `..._dry_started` and `..._dry_ended`. The HA package in
`laundry-log.yaml` adds a row to `sensor.washer_sessions` or
`sensor.dryer_sessions` (last 50, newest first) each time an end time
changes. Those are trigger-based template sensors, which restore their
attributes, so the log survives restarts. The dashboard shows them as two
tables. *Vibration swing* (std dev of the per-second RMS over a minute) and
*Vibration 1-min max* are there to help refine the split.

This is a first pass from one afternoon of data. Expect to tune *Washer level*
and *Washer timeout* once there are labelled runs.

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
