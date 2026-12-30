/* Prüft Profile und Einstellungen samt Neustart und Übernahme des Stands aus 0.1.0 */
#include <stdio.h>
#include <string.h>
#include "fortschritt.h"
#include "nvs.h"
#include "nvs_flash.h"

static int fehler, zahl;
#define PRUEFE(b) do { ++zahl; if (!(b)) { ++fehler; printf("FEHLER Zeile %d: %s\n", __LINE__, #b); } } while (0)

int main(void)
{
    /* Neues Gerät */
    PRUEFE(fortschritt_init() == ESP_OK);
    PRUEFE(profil_anzahl() == 1 && !strcmp(profil_name(0), "Profil 1") && profil_geloest(0) == 0);
    PRUEFE(licht_prozent() == 100 && ruhe_minuten() == 0 && hilfen_an());

    /* Stand aus 0.1.0 wird Profil 1 */
    nvs_flash_erase();
    unsigned char alt[SCOPEBUDDY_LESSON_COUNT] = { 7, 1 }; alt[SCOPEBUDDY_LESSON_COUNT - 1] = 4;
    nvs_set_blob(1, "geloest", alt, sizeof alt);
    fortschritt_init();
    PRUEFE(profil_geloest(0) == 5 && fortschritt_lesen(0) == 7 && fortschritt_lesen(SCOPEBUDDY_LESSON_COUNT - 1) == 4);
    size_t n = sizeof alt;
    PRUEFE(nvs_get_blob(1, "geloest", alt, &n) == ESP_ERR_NVS_NOT_FOUND);
    fortschritt_init();
    PRUEFE(profil_geloest(0) == 5);

    /* Profile sind getrennt und überstehen einen Neustart */
    PRUEFE(profil_neu("Jörg") && profil_aktiv() == 1 && profil_geloest(1) == 0);
    fortschritt_merken(3, 2); hilfen_setzen(false); licht_setzen(40); ruhe_setzen(15);
    int vorher = nvs_schreibzahl;
    fortschritt_merken(3, 2); licht_setzen(40);
    PRUEFE(nvs_schreibzahl == vorher); /* nichts Neues, also kein Schreiben */
    fortschritt_init();
    PRUEFE(profil_anzahl() == 2 && profil_aktiv() == 1 && !strcmp(profil_name(1), "Jörg"));
    PRUEFE(fortschritt_lesen(3) == 2 && !hilfen_an() && licht_prozent() == 40 && ruhe_minuten() == 15);
    profil_waehlen(0);
    PRUEFE(fortschritt_lesen(3) == 0 && hilfen_an() && profil_geloest(0) == 5);

    /* Zurücksetzen trifft nur ein Profil */
    profil_zuruecksetzen(0);
    PRUEFE(profil_geloest(0) == 0 && profil_geloest(1) == 1);

    /* Voll, umbenennen, löschen */
    for (int i = 2; i < PROFILE_MAX; ++i) { char t[8]; snprintf(t, sizeof t, "P%d", i); PRUEFE(profil_neu(t)); }
    PRUEFE(!profil_neu("zu viel") && profil_anzahl() == PROFILE_MAX);
    profil_umbenennen(2, "ÄÖÜäöüÄÖÜäöü"); /* 12 Zeichen, 24 Byte */
    PRUEFE(strlen(profil_name(2)) == 24);
    PRUEFE(profil_aktiv() == PROFILE_MAX - 1 && profil_loeschen(0) && profil_aktiv() == PROFILE_MAX - 2);
    PRUEFE(!strcmp(profil_name(0), "Jörg") && profil_geloest(0) == 1 && !strcmp(profil_name(profil_aktiv()), "P5"));
    PRUEFE(profil_loeschen(profil_aktiv()) && profil_aktiv() == 0);
    while (profil_anzahl() > 1) PRUEFE(profil_loeschen(1));
    PRUEFE(!profil_loeschen(0) && profil_anzahl() == 1 && !profil_loeschen(5));
    PRUEFE(!strcmp(profil_name(9), "") && profil_geloest(-1) == 0);

    /* Alles zurücksetzen, auch nach Neustart */
    alles_zuruecksetzen(); fortschritt_init();
    PRUEFE(profil_anzahl() == 1 && !strcmp(profil_name(0), "Profil 1") && profil_geloest(0) == 0 && licht_prozent() == 100);

    /* Block aus 0.2.0 (353 Byte, ohne Messkabel): Profile bleiben, Rest nach Vorgabe */
    PRUEFE(profil_neu("Alt")); fortschritt_merken(4, 3); licht_setzen(60);
    unsigned char block[1024]; size_t m = sizeof block;
    PRUEFE(nvs_get_blob(1, "daten", block, &m) == ESP_OK && m == 354);
    block[0] = 1; nvs_set_blob(1, "daten", block, 353); kabel_setzen(KABEL_ANZAHL); fortschritt_init();
    PRUEFE(profil_anzahl() == 2 && !strcmp(profil_name(1), "Alt") && fortschritt_lesen(4) == 4 && licht_prozent() == 60);
    PRUEFE(kabel() == KABEL_TASTKOPF_10);
    kabel_setzen(KABEL_KLEMMEN); fortschritt_init();
    PRUEFE(kabel() == KABEL_KLEMMEN && profil_anzahl() == 2 && profil_aktiv() == 1);

    /* Kaputter Block führt nicht zum Absturz */
    unsigned char muell[300]; memset(muell, 0xFF, sizeof muell);
    nvs_set_blob(1, "daten", muell, sizeof muell); fortschritt_init();
    PRUEFE(profil_anzahl() == 1 && !strcmp(profil_name(0), "Profil 1"));
    printf("Profile: %d Prüfungen, %d Fehler\n", zahl, fehler);
    return fehler ? 1 : 0;
}
