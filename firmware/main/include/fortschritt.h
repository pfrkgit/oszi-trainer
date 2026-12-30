#pragma once
/* Profile und Einstellungen. Alles liegt im NVS und bleibt ohne Strom erhalten. */
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "scopebuddy_lessons.h"

#define PROFILE_MAX 6
#define PROFIL_NAME_ZEICHEN 12                       /* Umlaute zählen als ein Zeichen */
#define PROFIL_NAME_BYTE (PROFIL_NAME_ZEICHEN * 2 + 1)
#define LICHT_MIN 5                                  /* Prozent, darunter ist nichts mehr zu lesen */

esp_err_t fortschritt_init(void);

/* Fortschritt des aktiven Profils, Bit 0..2 = Stufe 1..3 */
uint8_t fortschritt_lesen(scope_lesson_id_t id);
void fortschritt_merken(scope_lesson_id_t id, uint8_t stufe);

int profil_anzahl(void);
int profil_aktiv(void);
const char *profil_name(int nr);
int profil_geloest(int nr);                          /* gelöste Stufen, höchstens 3 je Lektion */
void profil_waehlen(int nr);
bool profil_neu(const char *name);                   /* legt an und wählt es, falsch wenn voll */
void profil_umbenennen(int nr, const char *name);
void profil_zuruecksetzen(int nr);
bool profil_loeschen(int nr);                        /* das letzte Profil bleibt immer */

/* Hilfen (Einstellen, Bild) gelten je Profil, Licht und Ruhe für das Gerät */
bool hilfen_an(void);
void hilfen_setzen(bool an);
uint8_t licht_prozent(void);
void licht_setzen(uint8_t prozent);
uint8_t ruhe_minuten(void);                          /* 0 = Display bleibt an */
void ruhe_setzen(uint8_t minuten);

/* Womit gemessen wird. Bestimmt die Hinweise, nicht das Signal. Werte liegen im Flash, nicht ändern. */
typedef enum { KABEL_TASTKOPF_10, KABEL_TASTKOPF_1, KABEL_KLEMMEN, KABEL_ANZAHL } kabel_t;
kabel_t kabel(void);
void kabel_setzen(kabel_t k);

void alles_zuruecksetzen(void);
