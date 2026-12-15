# Adding the washer and dryer log

Three steps: update the sensor, add the HA package, refresh the dashboard.

## 1. Update the sensor (ESPHome)

1. ESPHome Device Builder > `washer-sensor` > **Edit**.
2. Replace everything with the new `washer-sensor.yaml`. **Save**.
3. **Install > Wirelessly**.

New entities: *Wash cycle*, *Dry cycle*, *Wash/Dry started*, *Wash/Dry ended*,
*Vibration swing*, *Vibration 1-min max*, and four tunables (*Washer level*,
*Washer start seconds*, *Washer timeout*, *Dryer confirm time*).

## 2. Add the log package (HA config)

The config share is H: on your PC, so you can do this in File Explorer.

1. Open `H:\configuration.yaml` and check for a `packages:` line. If there is none, add:

   ```yaml
   homeassistant:
     packages: !include_dir_named packages
   ```

   If `homeassistant:` already exists, add only the `packages:` line under it.
2. Create the folder `H:\packages` if it doesn't exist, and save
   `laundry-log.yaml` into it as `laundry_log.yaml`.
3. In HA: **Developer tools > YAML > Check configuration**, then **Restart**.

You should then have `sensor.washer_sessions`, `sensor.dryer_sessions` (both
0 to start) and `input_button.laundry_log_clear`.

## 3. Refresh the dashboard

Washer dashboard > pencil > three dots > **Raw configuration editor**, replace
everything with the new `dashboard.yaml`, **Save**. The new cards are at the top.

## Notes

* The log fills from now on. Past runs aren't back-filled.
* Times are estimates. Starts and ends are back-dated by the firmware, so they
  should be within a minute or two of the real ones.
* *Clear laundry log* (on the tuning card) empties both lists, handy after testing.
