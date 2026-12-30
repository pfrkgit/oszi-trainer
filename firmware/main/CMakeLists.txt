file(GLOB schriften "schrift/*.c")
idf_component_register(
    SRCS main.c board.c signal_ausgabe.c rmt_folge.c scopebuddy_lessons.c einstellhilfe.c fortschritt.c ui.c ui_einstellungen.c ${schriften}
    INCLUDE_DIRS include
    REQUIRES esp_driver_gpio esp_driver_i2c esp_driver_ledc esp_driver_rmt esp_driver_tsens esp_app_format esp_lcd esp_timer nvs_flash esp_psram)
