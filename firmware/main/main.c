#include "board.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "fortschritt.h"
#include "pins.h"
#include "signal_ausgabe.h"
#include "ui.h"

static const char *TAG = "TRAINER";

static ui_dienste_t hardware = {
    .signal_start = signal_start,
    .signal_stopp = signal_stopp,
    .rechteck = signal_rechteck,
    .licht = board_licht,
    .chip_temperatur = board_chip_temperatur,
    .i2c_bausteine = board_i2c,
};

void app_main(void)
{
    ESP_ERROR_CHECK(signal_init()); /* zuerst: Ausgänge sicher auf LOW */
    esp_err_t e = fortschritt_init();
    if (e != ESP_OK) ESP_LOGE(TAG, "Fortschritt wird nicht gespeichert: %s", esp_err_to_name(e));
    bool touch_ok = false;
    ESP_ERROR_CHECK(board_start(&touch_ok));
    if (lvgl_port_lock(0)) {
        hardware.fassung = esp_app_get_description()->version;
        ui_start(&hardware);
        if (!touch_ok) ui_meldung("Touch antwortet nicht.\nGerät stromlos machen und neu starten.");
        lvgl_port_unlock();
    }
    board_licht(licht_prozent());
    ESP_LOGI(TAG, "Bereit. CH1 = %s, CH2 = %s", NAME_CH1, NAME_CH2);
}
