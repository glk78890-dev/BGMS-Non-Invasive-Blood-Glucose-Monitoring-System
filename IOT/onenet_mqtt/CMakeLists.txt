idf_component_register(SRCS "onenet_mqtt.c"
                    INCLUDE_DIRS "."
                    REQUIRES nvs_flash esp_wifi esp_event esp_netif mqtt json )

                    