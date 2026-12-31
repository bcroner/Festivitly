idf_component_register(
    SRCS "main.cpp"
    INCLUDE_DIRS "../include" "."
    REQUIRES driver esp_wifi esp_netif nvs_flash lwip esp_timer
)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++20 -Wall -Wextra)
