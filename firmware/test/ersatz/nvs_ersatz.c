#include <stdlib.h>
#include <string.h>
#include "nvs.h"
#include "nvs_flash.h"
static struct { char name[16]; unsigned char inhalt[1024]; size_t n; } platz[4];
int nvs_schreibzahl;
static int finde(const char *name) { for (int i = 0; i < 4; ++i) if (!strcmp(platz[i].name, name)) return i; return -1; }
esp_err_t nvs_flash_init(void) { return ESP_OK; }
esp_err_t nvs_flash_erase(void) { memset(platz, 0, sizeof platz); return ESP_OK; }
esp_err_t nvs_open(const char *b, int a, nvs_handle_t *h) { (void)b; (void)a; *h = 1; return ESP_OK; }
esp_err_t nvs_commit(nvs_handle_t h) { (void)h; return ESP_OK; }
esp_err_t nvs_get_blob(nvs_handle_t h, const char *name, void *ziel, size_t *n)
{
    (void)h; int i = finde(name);
    if (i < 0) return ESP_ERR_NVS_NOT_FOUND;
    if (platz[i].n > *n) return ESP_ERR_NVS_INVALID_LENGTH;
    memcpy(ziel, platz[i].inhalt, platz[i].n); *n = platz[i].n; return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t h, const char *name, const void *q, size_t n)
{
    (void)h; int i = finde(name); if (i < 0) i = finde("");
    if (i < 0 || n > sizeof platz[0].inhalt) return ESP_FAIL;
    strncpy(platz[i].name, name, 15); memcpy(platz[i].inhalt, q, n); platz[i].n = n; ++nvs_schreibzahl; return ESP_OK;
}
esp_err_t nvs_erase_key(nvs_handle_t h, const char *name)
{
    (void)h; int i = finde(name); if (i < 0) return ESP_ERR_NVS_NOT_FOUND;
    memset(&platz[i], 0, sizeof platz[i]); return ESP_OK;
}
