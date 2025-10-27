idf_component_register(SRCS "RUTONOV.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_wifi esp_event nvs_flash esp_netif led_strip esp_driver_gpio)
