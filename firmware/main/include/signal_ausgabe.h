#pragma once
#include "esp_err.h"
#include "scopebuddy_lessons.h"

esp_err_t signal_init(void);
/* Beendet das laufende Signal und startet das neue. */
esp_err_t signal_start(const scope_signal_spec_t *signal);
/* Rechteck auf beiden Kanälen, gleiche Phase. 10 Hz bis 1 MHz. */
esp_err_t signal_rechteck(uint32_t hertz, uint8_t prozent);
/* Beide Ausgänge auf LOW. */
esp_err_t signal_stopp(void);
