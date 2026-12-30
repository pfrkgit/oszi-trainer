#pragma once
#include <stdbool.h>
#include "esp_err.h"

/* Startet Display, LVGL und Touch. Fehlt nur der Touch, ist das Ergebnis ESP_OK
 * und *touch_ok falsch, damit die Oberfläche eine Meldung zeigen kann. */
esp_err_t board_start(bool *touch_ok);
void board_licht(uint8_t prozent);          /* 0 = aus */
bool board_chip_temperatur(float *grad);    /* im ESP32-S3, nicht die Raumtemperatur */
const char *board_i2c(void);                /* beim Start gefundene Adressen, z. B. "0x5D (Touch)" */
