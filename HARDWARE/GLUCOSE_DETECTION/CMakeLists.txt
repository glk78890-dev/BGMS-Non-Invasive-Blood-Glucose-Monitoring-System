idf_component_register(SRCS "glucose_detection.c"
                    INCLUDE_DIRS "."
                    REQUIRES driver esp_timer freertos ADS1115 AD9954)

                    