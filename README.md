# zmk-connection-led

ZMK module that shows the connection status on the board's onboard LEDs:

- 🔵 **Blue** (`led2`): connected — BLE host, split peer link, or USB HID
- 🔴 **Red** (`led0`): not connected

On a split keyboard:

- **Central half**: the LED reflects the connection to the host (BLE or USB).
  The BLE link to the other half is intentionally ignored.
- **Peripheral half**: the LED reflects the link to the central half.

## Board support

Designed for the **Seeed XIAO BLE** (nRF52840), which has onboard LEDs:

| LED | Color | Pin | DT node |
| --- | ----- | --- | ------- |
| LED1 | red | P0.26 | `led0` |
| LED3 | blue | P0.06 | `led2` |

Any board defining `led0` (red) and `led2` (blue) as `gpio-leds` works.

## Usage

1. Add the module to `config/west.yml`:

   ```yaml
   - name: zmk-connection-led
     remote: rain-bbb   # or: url-base: https://github.com/rain-bbb
     revision: main
   ```

2. Enable it in your shield config (e.g. `KUKEY42_R.conf`):

   ```
   CONFIG_ZMK_CONNECTION_LED=y
   ```

No device tree changes are needed.

## How it works

- Registers an additional `bt_conn_cb` with the Zephyr Bluetooth host
  (multiple connection callbacks are supported) and counts connections in
  which the keyboard plays the **peripheral** role:
  - central half → host BLE connections (the split link uses the central
    role and is excluded)
  - peripheral half → the link to the central half
- Subscribes to ZMK's `zmk_usb_conn_state_changed` event for USB HID state.
- Drives `led0` / `led2` as plain GPIOs (polarity is handled from the
  device tree, `GPIO_ACTIVE_LOW` on the XIAO BLE).
