#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "scopebuddy_lessons.h"

/* Verbindung zur Hardware. Der PC-Test setzt hier Ersatzfunktionen ein. */
typedef struct {
    esp_err_t (*signal_start)(const scope_signal_spec_t *signal);
    esp_err_t (*signal_stopp)(void);
    esp_err_t (*rechteck)(uint32_t hertz, uint8_t prozent); /* dasselbe Signal auf CH1 und CH2 */
    void (*licht)(uint8_t prozent);                        /* 0 = aus */
    bool (*chip_temperatur)(float *grad);
    const char *(*i2c_bausteine)(void);
    const char *fassung;
} ui_dienste_t;

/* Nur mit gesperrtem LVGL aufrufen */
void ui_start(const ui_dienste_t *dienste);
void ui_meldung(const char *text);
