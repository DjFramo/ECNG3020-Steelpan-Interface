idf_component_register(SRCS "audio_out.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_driver_i2s
                       PRIV_REQUIRES hub_board esp_common log freertos)
