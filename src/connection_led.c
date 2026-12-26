/*
 * Copyright (c) 2026 rain-bbb
 * SPDX-License-Identifier: MIT
 *
 * Connection status LED for ZMK keyboards.
 *
 * Shows the connection status on the board's onboard LEDs:
 *   - Blue  (led2): connected - BLE host, split peer link, or USB HID
 *   - Red   (led0): not connected
 *
 * On a split keyboard's central half, the BLE link to the other half
 * (central role) is deliberately excluded: the LED reflects the connection
 * to the host (or USB). On the peripheral half, the only BLE link is the
 * one to the central half.
 *
 * Board requirement: led0 (red) and led2 (blue) must exist as gpio-leds,
 * e.g. Seeed XIAO BLE (nRF52840): led0 = P0.26 (red), led2 = P0.06 (blue).
 */

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/device.h>
#include <zephyr/init.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>

#include <zmk/event_manager.h>

#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#include <zmk/usb.h>
#include <zmk/events/usb_conn_state_changed.h>
#endif

#if !DT_NODE_EXISTS(DT_NODELABEL(led0)) || !DT_NODE_EXISTS(DT_NODELABEL(led2))
#error "zmk-connection-led: board must define led0 (red) and led2 (blue) as gpio-leds (e.g. Seeed XIAO BLE)"
#endif

LOG_MODULE_REGISTER(zmk_connection_led, CONFIG_ZMK_LOG_LEVEL);

static const struct gpio_dt_spec led_red = GPIO_DT_SPEC_GET(DT_NODELABEL(led0), gpios);
static const struct gpio_dt_spec led_blue = GPIO_DT_SPEC_GET(DT_NODELABEL(led2), gpios);

/*
 * BLE connections in which this device plays the peripheral role:
 *  - central half: connections to the host (the split link to the
 *    peripheral half uses the central role and is excluded)
 *  - peripheral half: the link to the central half
 */
static int peripheral_role_conns;

#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
static bool usb_hid;
#endif

static void update_led(void)
{
	const bool connected = (peripheral_role_conns > 0)
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
				|| usb_hid
#endif
	;

	gpio_pin_set_dt(&led_red, connected ? 0 : 1);
	gpio_pin_set_dt(&led_blue, connected ? 1 : 0);
}

static bool has_peripheral_role(struct bt_conn *conn)
{
	struct bt_conn_info info;

	bt_conn_get_info(conn, &info);
	return info.role == BT_CONN_ROLE_PERIPHERAL;
}

static void bt_connected(struct bt_conn *conn, uint8_t err)
{
	if (err != 0) {
		/* Connection attempt failed - stay red */
		LOG_WRN("Connection attempt failed (err 0x%02x), staying disconnected", err);
		return;
	}

	if (has_peripheral_role(conn)) {
		peripheral_role_conns++;
		update_led();
	}
}

static void bt_disconnected(struct bt_conn *conn, uint8_t reason)
{
	if (has_peripheral_role(conn) && peripheral_role_conns > 0) {
		peripheral_role_conns--;
		update_led();
	}
}

static struct bt_conn_cb conn_callbacks = {
	.connected = bt_connected,
	.disconnected = bt_disconnected,
};

#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
static int usb_conn_listener(const zmk_event_t *eh)
{
	const struct zmk_usb_conn_state_changed *ev = as_zmk_usb_conn_state_changed(eh);

	if (ev != NULL) {
		usb_hid = (ev->conn_state == ZMK_USB_CONN_HID);
		update_led();
	}

	return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(zmk_connection_led_usb, usb_conn_listener);
ZMK_SUBSCRIPTION(zmk_connection_led_usb, zmk_usb_conn_state_changed);
#endif /* CONFIG_USB_DEVICE_STACK */

static int connection_led_init(void)
{
	if (!gpio_is_ready_dt(&led_red) || !gpio_is_ready_dt(&led_blue)) {
		LOG_ERR("LED GPIO not ready");
		return -ENODEV;
	}

	gpio_pin_configure_dt(&led_red, GPIO_OUTPUT_INACTIVE);
	gpio_pin_configure_dt(&led_blue, GPIO_OUTPUT_INACTIVE);

	bt_conn_cb_register(&conn_callbacks);

	/* Initial state: red until something connects */
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
	usb_hid = (zmk_usb_get_conn_state() == ZMK_USB_CONN_HID);
#endif
	update_led();

	LOG_INF("Connection status LED ready");
	return 0;
}
SYS_INIT(connection_led_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);