idf_component_register(
    SRCS
        "main.cpp"
        "console/console.cpp"
        "console/system_commands.cpp"
        "console/network_commands.cpp"
        "network/wifi.cpp"
        "network/mqtt.cpp"
        "network/weather.cpp"
        "network/portal.cpp"
        "network/ota.cpp"
        "device/memory.cpp"
        "display/display.cpp" 
        "display/screen.cpp"
        "display/blocks/blocks.cpp"
        "display/parseLayout/layout.cpp"
    INCLUDE_DIRS "."
    PRIV_REQUIRES
        esp_https_ota
        dns_server
        esp_http_server
        esp_http_client
        console
        esp_app_format
        esp_driver_gpio
        esp_driver_uart
        esp_event
        esp_netif
        esp_timer
        esp_wifi
        json
        lwip
        mbedtls
        nvs_flash
        spi_flash
        layout_parser
    EMBED_FILES "../front/dist/index.html.gz"
)

# turbo_helper only if the top CMakeLists.txt found it (main.cpp checks with __has_include)
idf_component_optional_requires(PRIVATE turbo_helper)
