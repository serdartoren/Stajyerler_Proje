#Add sources from ui directory
file(GLOB_RECURSE SRC_UI ${CMAKE_SOURCE_DIR} "ui/*.c")

idf_component_register(SRCS "main.c" ${SRC_UI} "buton_oyunu/buton_oyunu.c"
                    INCLUDE_DIRS "." "ui" "buton_oyunu"
		    REQUIRES driver esp_wifi DFRobotDFPlayerMini json                  
		    PRIV_REQUIRES espressif__esp_lcd_touch_ft5x06 nvs_flash esp_event esp_netif esp_http_client)
