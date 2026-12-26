zephyr_library_sources_ifdef(CONFIG_ZMK_CONNECTION_LED src/connection_led.c)
# ZMK public headers (zmk/usb.h, zmk/event_manager.h, zmk/events/...)
zephyr_library_include_directories(${APPLICATION_SOURCE_DIR}/include)
