#pragma once
/* Ersatz für den Test am PC: NVS im Arbeitsspeicher, siehe nvs_ersatz.c */
#include <stddef.h>
#include "esp_err.h"
typedef int nvs_handle_t;
#define NVS_READWRITE 1
#define ESP_ERR_NVS_NO_FREE_PAGES 0x110d
#define ESP_ERR_NVS_NEW_VERSION_FOUND 0x1110
#define ESP_ERR_NVS_NOT_FOUND 0x1102
#define ESP_ERR_NVS_INVALID_LENGTH 0x110c
esp_err_t nvs_open(const char *bereich, int art, nvs_handle_t *h);
esp_err_t nvs_get_blob(nvs_handle_t h, const char *name, void *ziel, size_t *n);
esp_err_t nvs_set_blob(nvs_handle_t h, const char *name, const void *quelle, size_t n);
esp_err_t nvs_erase_key(nvs_handle_t h, const char *name);
esp_err_t nvs_commit(nvs_handle_t h);
extern int nvs_schreibzahl;
