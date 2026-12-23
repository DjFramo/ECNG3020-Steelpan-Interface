# The mixer under test is the real one, compiled from steelpan_hub, not a copy
set(HUB_MAIN "../../../steelpan_hub/main")
idf_component_register(SRCS "main.c" "${HUB_MAIN}/mixer.c"
                       INCLUDE_DIRS "." "${HUB_MAIN}"
                       PRIV_REQUIRES hub_board audio_out sample_store esp_timer esp_driver_gpio freertos)
