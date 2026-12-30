#pragma once
#include <stdio.h>
#include "esp_err.h"
#define ESP_RETURN_ON_ERROR(x, tag, ...) do { esp_err_t e_ = (x); if (e_ != ESP_OK) return e_; } while (0)
#define ESP_LOGE(tag, ...) do { printf("%s: ", tag); printf(__VA_ARGS__); printf("\n"); } while (0)
static inline const char *esp_err_to_name(esp_err_t e) { (void)e; return "Fehler"; }
