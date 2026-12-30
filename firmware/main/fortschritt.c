/* Profile mit gelösten Aufgaben und die Einstellungen im Flash (NVS) merken.
 * Alles steht in einem Block, der in einem Zug geschrieben wird. */
#include "fortschritt.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "esp_check.h"
#include "nvs.h"
#include "nvs_flash.h"

#define FASSUNG 2
#define LEKTIONEN_PLATZ 32 /* fest, damit neue Lektionen den gespeicherten Block nicht ändern */
#define SCHLUESSEL "daten"
#define SCHLUESSEL_ALT "geloest" /* Firmware 0.1.0: ein Stand ohne Profile */

_Static_assert(SCOPEBUDDY_LESSON_COUNT <= LEKTIONEN_PLATZ, "Speicherplatz für Lektionen reicht nicht");

typedef struct {
    char name[PROFIL_NAME_BYTE];
    uint8_t ohne_hilfen;
    uint8_t geloest[LEKTIONEN_PLATZ];
} profil_t;

typedef struct {
    uint8_t fassung, anzahl, aktiv, licht, ruhe;
    profil_t profil[PROFILE_MAX];
    uint8_t kabel; /* ab Fassung 2. Neues immer hinten anfügen */
} daten_t;

#define LAENGE_1 offsetof(daten_t, kabel) /* Block aus Firmware 0.2.0 */

static const char *TAG = "FORTSCHRITT";
static daten_t d;
static nvs_handle_t speicher;

static void name_setzen(profil_t *p, const char *name)
{
    memset(p->name, 0, sizeof(p->name));
    strncpy(p->name, name, sizeof(p->name) - 1);
}

static void werkszustand(void)
{
    memset(&d, 0, sizeof(d));
    d.fassung = FASSUNG;
    d.anzahl = 1;
    d.licht = 100;
    name_setzen(&d.profil[0], "Profil 1");
}

static void sichern(void)
{
    if (!speicher) return;
    esp_err_t e = nvs_set_blob(speicher, SCHLUESSEL, &d, sizeof(d));
    if (e == ESP_OK) e = nvs_commit(speicher);
    if (e != ESP_OK) ESP_LOGE(TAG, "Speichern: %s", esp_err_to_name(e));
}

static bool brauchbar(size_t laenge)
{
    if (laenge != sizeof(d) || d.fassung != FASSUNG || d.anzahl < 1 || d.anzahl > PROFILE_MAX ||
        d.aktiv >= d.anzahl || d.licht < LICHT_MIN || d.licht > 100 || d.kabel >= KABEL_ANZAHL) return false;
    for (int i = 0; i < d.anzahl; ++i) if (d.profil[i].name[PROFIL_NAME_BYTE - 1]) return false;
    return true;
}

esp_err_t fortschritt_init(void)
{
    werkszustand();
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "NVS löschen");
        e = nvs_flash_init();
    }
    ESP_RETURN_ON_ERROR(e, TAG, "NVS");
    ESP_RETURN_ON_ERROR(nvs_open("trainer", NVS_READWRITE, &speicher), TAG, "NVS öffnen");
    size_t n = sizeof(d);
    if (nvs_get_blob(speicher, SCHLUESSEL, &d, &n) == ESP_OK) {
        if (n == LAENGE_1 && d.fassung == 1) { /* Profile aus 0.2.0 behalten */
            d.fassung = FASSUNG;
            d.kabel = KABEL_TASTKOPF_10;
            n = sizeof(d);
        }
        if (brauchbar(n)) return ESP_OK;
    }
    werkszustand();
    uint8_t alt[SCOPEBUDDY_LESSON_COUNT];
    n = sizeof(alt);
    if (nvs_get_blob(speicher, SCHLUESSEL_ALT, alt, &n) == ESP_OK && n == sizeof(alt)) {
        memcpy(d.profil[0].geloest, alt, sizeof(alt)); /* Stand aus 0.1.0 übernehmen */
        sichern();
        nvs_erase_key(speicher, SCHLUESSEL_ALT);
        nvs_commit(speicher);
    }
    return ESP_OK;
}

uint8_t fortschritt_lesen(scope_lesson_id_t id)
{
    return id < SCOPEBUDDY_LESSON_COUNT ? d.profil[d.aktiv].geloest[id] : 0;
}

void fortschritt_merken(scope_lesson_id_t id, uint8_t stufe)
{
    if (id >= SCOPEBUDDY_LESSON_COUNT || stufe < 1 || stufe > 3) return;
    uint8_t *g = &d.profil[d.aktiv].geloest[id];
    if (*g >> (stufe - 1) & 1) return;
    *g |= (uint8_t)(1U << (stufe - 1));
    sichern();
}

static bool gibt_es(int nr) { return nr >= 0 && nr < d.anzahl; }

int profil_anzahl(void) { return d.anzahl; }
int profil_aktiv(void) { return d.aktiv; }
const char *profil_name(int nr) { return gibt_es(nr) ? d.profil[nr].name : ""; }

int profil_geloest(int nr)
{
    int n = 0;
    if (!gibt_es(nr)) return 0;
    for (int i = 0; i < SCOPEBUDDY_LESSON_COUNT; ++i) {
        for (int b = 0; b < 3; ++b) n += d.profil[nr].geloest[i] >> b & 1;
    }
    return n;
}

void profil_waehlen(int nr)
{
    if (!gibt_es(nr) || nr == d.aktiv) return;
    d.aktiv = (uint8_t)nr;
    sichern();
}

bool profil_neu(const char *name)
{
    if (d.anzahl >= PROFILE_MAX) return false;
    profil_t *p = &d.profil[d.anzahl];
    memset(p, 0, sizeof(*p));
    name_setzen(p, name);
    d.aktiv = d.anzahl++;
    sichern();
    return true;
}

void profil_umbenennen(int nr, const char *name)
{
    if (!gibt_es(nr)) return;
    name_setzen(&d.profil[nr], name);
    sichern();
}

void profil_zuruecksetzen(int nr)
{
    if (!gibt_es(nr)) return;
    memset(d.profil[nr].geloest, 0, sizeof(d.profil[nr].geloest));
    sichern();
}

bool profil_loeschen(int nr)
{
    if (!gibt_es(nr) || d.anzahl < 2) return false;
    memmove(&d.profil[nr], &d.profil[nr + 1], (size_t)(d.anzahl - nr - 1) * sizeof(profil_t));
    --d.anzahl;
    memset(&d.profil[d.anzahl], 0, sizeof(profil_t));
    if (d.aktiv > nr) --d.aktiv;
    else if (d.aktiv == nr) d.aktiv = 0;
    sichern();
    return true;
}

bool hilfen_an(void) { return !d.profil[d.aktiv].ohne_hilfen; }
void hilfen_setzen(bool an) { d.profil[d.aktiv].ohne_hilfen = !an; sichern(); }

uint8_t licht_prozent(void) { return d.licht; }
void licht_setzen(uint8_t prozent)
{
    if (prozent > 100) prozent = 100;
    if (prozent < LICHT_MIN) prozent = LICHT_MIN;
    if (prozent == d.licht) return;
    d.licht = prozent;
    sichern();
}

uint8_t ruhe_minuten(void) { return d.ruhe; }
void ruhe_setzen(uint8_t minuten) { d.ruhe = minuten; sichern(); }

kabel_t kabel(void) { return (kabel_t)d.kabel; }
void kabel_setzen(kabel_t k) { if (k < KABEL_ANZAHL) { d.kabel = (uint8_t)k; sichern(); } }

void alles_zuruecksetzen(void) { werkszustand(); sichern(); }
