idf_component_register(SRCS "main.c" "mixer.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES hub_board audio_out sample_store esp_timer esp_driver_gpio freertos)
