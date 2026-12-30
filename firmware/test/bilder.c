/* Startet die echte Oberfläche am PC, bedient sie über Touch-Punkte und
 * speichert Bildschirmfotos als BMP. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "einstellhilfe.h"
#include "fortschritt.h"
#include "lvgl.h"
#include "ui.h"

static uint32_t zufall = 2026;
uint32_t esp_random(void)
{
    zufall ^= zufall << 13; zufall ^= zufall >> 17; zufall ^= zufall << 5;
    return zufall;
}

static uint16_t puffer[480 * 480];
static int finger_x, finger_y, finger, starts, stopps, fehler;
static int licht_jetzt = -1; static uint32_t recht_hz; static uint8_t recht_p;
static uint32_t zeit;

static uint32_t tick(void) { return zeit; }
static void spuelen(lv_display_t *d, const lv_area_t *a, uint8_t *p) { (void)a; (void)p; lv_display_flush_ready(d); }
static void lesen(lv_indev_t *i, lv_indev_data_t *d)
{
    (void)i; d->point.x = finger_x; d->point.y = finger_y;
    d->state = finger ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}
static void lauf(int ms) { for (int i = 0; i < ms; i += 5) { zeit += 5; lv_timer_handler(); } }
static void tippe(int x, int y) { finger_x = x; finger_y = y; finger = 1; lauf(80); finger = 0; lauf(120); }
static void ziehe(int x, int y0, int y1)
{
    finger_x = x; finger_y = y0; finger = 1; lauf(40);
    for (int i = 1; i <= 20; ++i) { finger_y = y0 + (y1 - y0) * i / 20; lauf(20); }
    lauf(200); finger = 0; lauf(800);
}

static void foto(const char *name)
{
    char datei[64];
    snprintf(datei, sizeof datei, "%s.bmp", name);
    lv_obj_invalidate(lv_screen_active()); lauf(60);
    FILE *f = fopen(datei, "wb");
    if (!f) { ++fehler; return; }
    uint32_t gr = 480 * 480 * 3, kopf[13] = { 54 + gr, 0, 54, 40, 480, 480, 1 | 24 << 16, 0, gr, 2835, 2835, 0, 0 };
    fwrite("BM", 1, 2, f); fwrite(kopf, 4, 13, f);
    for (int y = 479; y >= 0; --y) for (int x = 0; x < 480; ++x) {
        uint16_t p = puffer[y * 480 + x];
        uint8_t b[3] = { (uint8_t)((p & 31) << 3), (uint8_t)((p >> 5 & 63) << 2), (uint8_t)((p >> 11) << 3) };
        fwrite(b, 1, 3, f);
    }
    fclose(f);
}

static esp_err_t start(const scope_signal_spec_t *s) { (void)s; ++starts; return ESP_OK; }
static esp_err_t stopp(void) { ++stopps; return ESP_OK; }
static esp_err_t rechteck(uint32_t hz, uint8_t p) { recht_hz = hz; recht_p = p; return ESP_OK; }
static void licht(uint8_t p) { licht_jetzt = p; }
static bool temperatur(float *g) { *g = 41.6f; return true; }
static const char *i2c(void) { return "0x5D (Touch)"; }
static const ui_dienste_t hardware = { start, stopp, rechteck, licht, temperatur, i2c, "0.0.0 (PC)" };
#define SOLL(b) do { if (!(b)) { ++fehler; printf("FEHLER Zeile %d: %s\n", __LINE__, #b); } } while (0)

#define TAB(n) tippe(60 + (n) * 119, 445)

/* Meldet Beschriftungen, die über ihren Kasten hinausragen */
static void ueberlauf(lv_obj_t *o, const char *wo)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) {
        lv_obj_t *k = lv_obj_get_child(o, (int32_t)i);
        if (lv_obj_check_type(k, &lv_label_class) && !lv_obj_is_scrollable(o)) {
            lv_area_t a, b; lv_obj_get_coords(k, &a); lv_obj_get_coords(o, &b);
            if (a.x1 < b.x1 || a.x2 > b.x2 || a.y1 < b.y1 || a.y2 > b.y2 + 1) {
                printf("ZU GROSS %s: \"%s\"\n", wo, lv_label_get_text(k)); ++fehler;
            }
        }
        ueberlauf(k, wo);
    }
}

/* Tippt auf die Beschriftung mit diesem Text, rollt vorher hin */
static lv_obj_t *suche(lv_obj_t *o, const char *text)
{
    for (int32_t i = (int32_t)lv_obj_get_child_count(o) - 1; i >= 0; --i) { /* oberstes zuerst */
        lv_obj_t *k = lv_obj_get_child(o, i);
        if (lv_obj_check_type(k, &lv_label_class) && !strcmp(lv_label_get_text(k), text)) return k;
        if ((k = suche(k, text)) != NULL) return k;
    }
    return NULL;
}
static void tippe_text(const char *text)
{
    lv_obj_t *k = suche(lv_screen_active(), text);
    if (!k) { ++fehler; printf("FEHLT: \"%s\"\n", text); return; }
    lv_obj_scroll_to_view_recursive(k, LV_ANIM_OFF); lauf(20);
    lv_area_t a; lv_obj_get_coords(k, &a);
    tippe((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
}
static void seite(const char *name) { ueberlauf(lv_screen_active(), name); foto(name); }
/* Taste in Reihe r (0..4), Spalte s von n */
static void taste(int r, int s, int n) { tippe(12 + 456 * (2 * s + 1) / (2 * n), 130 + 338 * (2 * r + 1) / 10); }

static void menue_pruefen(void)
{
    lv_obj_clean(lv_screen_active()); lauf(20);
    ui_start(&hardware); lauf(50);
    tippe(440, 30); seite("m01-einstellungen");
    SOLL(suche(lv_screen_active(), "Helligkeit"));

    /* Helligkeit: Schieber ans linke Ende, bleibt über dem Mindestwert */
    lv_obj_t *h = suche(lv_screen_active(), "Helligkeit"); lv_area_t a; lv_obj_get_coords(h, &a);
    tippe(12 + 30 + 198, a.y1 + 53); SOLL(licht_jetzt > 45 && licht_jetzt < 60 && licht_prozent() == licht_jetzt);
    tippe(12 + 20, a.y1 + 53); SOLL(licht_prozent() == LICHT_MIN);

    ziehe(240, 440, 100); ziehe(240, 440, 100); seite("m02-einstellungen-unten");

    /* Display aus und wecken: die weckende Berührung darf nichts auslösen */
    tippe_text("5 min"); SOLL(ruhe_minuten() == 5);
    for (int i = 0; i < 310; ++i) { zeit += 1000; lv_timer_handler(); }
    SOLL(licht_jetzt == 0);
    lv_obj_t *vor = suche(lv_screen_active(), "Nie"); lv_obj_get_coords(vor, &a);
    tippe(a.x1 + 5, a.y1 + 5); SOLL(licht_jetzt == LICHT_MIN && ruhe_minuten() == 5);
    tippe_text("Nie"); SOLL(ruhe_minuten() == 0);

    /* Profile */
    tippe_text("Profile"); seite("m03-profile");
    SOLL(profil_geloest(0) >= 3);
    int stand = profil_geloest(0);
    tippe_text("Neues Profil"); seite("m04-name");
    taste(4, 2, 3); SOLL(profil_anzahl() == 1);               /* leer: OK tut nichts */
    taste(2, 0, 10); taste(2, 9, 10); taste(3, 9, 10); taste(3, 6, 10); /* A Ö löschen M */
    taste(4, 1, 3); taste(1, 0, 10); taste(3, 7, 10); taste(0, 0, 10);  /* Leer Q Ä 1 */
    foto("m05-name-eingabe");
    taste(4, 2, 3); SOLL(profil_anzahl() == 2 && profil_aktiv() == 1);
    printf("Eingegebener Name: %s\n", profil_name(1)); SOLL(!strcmp(profil_name(1), "Am Qä1"));
    for (int i = 2; i < PROFILE_MAX; ++i) {
        tippe_text("Neues Profil"); for (int b = 0; b < 14; ++b) taste(1, 1, 10); taste(4, 2, 3); /* 12 mal W */
        SOLL(profil_anzahl() == i + 1 && strlen(profil_name(i)) == PROFIL_NAME_ZEICHEN);
    }
    SOLL(!suche(lv_screen_active(), "Neues Profil")); seite("m06-profile-voll");
    tippe(30, 30); seite("m07-langer-name"); tippe_text("Profile");
    for (int i = PROFILE_MAX; i > 2; --i) {
        tippe_text("Löschen"); if (i == 3) seite("m08-loeschen");
        tippe(350, 420); SOLL(profil_anzahl() == i - 1);
        if (i > 3) { tippe(240, 60 + 74 * 2 + 30); SOLL(profil_aktiv() == 2); }
    }
    tippe_text("Profil 1"); SOLL(profil_aktiv() == 0);
    tippe_text("Zurücksetzen"); seite("m09-zuruecksetzen"); tippe(100, 420); SOLL(profil_geloest(0) == stand); /* Abbruch */
    tippe_text("Zurücksetzen"); tippe(350, 420); SOLL(profil_geloest(0) == 0 && profil_anzahl() == 2);
    tippe_text("Umbenennen"); taste(4, 2, 3); SOLL(!strcmp(profil_name(0), "Profil 1"));
    tippe(30, 30);

    /* Messkabel ändert die Hinweise */
    static const struct { const char *knopf, *zeile; } arten[] = {
        { "Tastk. 1×", "Tastkopf 1×" }, { "Tastk. 10×", "Tastkopf 10×" }, { "Klemmen", "Klemmen, Probe 1×" } };
    for (int i = 0; i < 3; ++i) {
        tippe_text(arten[i].knopf);
        tippe_text("Rechteck-Test"); ueberlauf(lv_screen_active(), "Rechteck Kabel"); if (i == 2) foto("m18-rechteck-klemmen"); tippe(30, 30);
        tippe(30, 30); tippe(200, 150);
        SOLL(suche(lv_screen_active(), i == 2 ? "Schwarze Klemme an GND" : "Masse der Tastköpfe an GND"));
        if (i == 2) foto("m19-aufgabe-klemmen");
        TAB(1); SOLL(suche(lv_screen_active(), arten[i].zeile)); ueberlauf(lv_screen_active(), "Einstellen Kabel");
        if (i == 2) { ziehe(240, 400, 120); ziehe(240, 400, 120); foto("m20-einstellen-klemmen"); }
        tippe(30, 30); tippe(440, 30);
    }
    lv_obj_scroll_to_view_recursive(suche(lv_screen_active(), "Profile"), LV_ANIM_OFF); seite("m21-messkabel");

    /* Ohne Hilfen gibt es nur Aufgabe und Prüfen */
    tippe_text("An"); SOLL(!hilfen_an());
    tippe(30, 30); tippe(200, 150); seite("m10-ohne-hilfen");
    SOLL(!suche(lv_screen_active(), "Einstellen") && suche(lv_screen_active(), "Prüfen"));
    tippe(360, 445); foto("m11-ohne-hilfen-pruefen"); tippe(30, 30); tippe(440, 30); tippe_text("Aus"); SOLL(hilfen_an());

    /* Rechteck: alle Frequenzen und Tastgrade */
    tippe_text("Rechteck-Test"); SOLL(recht_hz == 1000 && recht_p == 50); seite("m12-rechteck");
    for (int i = 0; i < 12; ++i) { tippe(428, 96); ueberlauf(lv_screen_active(), "Rechteck"); }
    SOLL(recht_hz == 1000000); foto("m13-rechteck-1mhz");
    tippe(80, 160); SOLL(recht_p == 25);
    for (int i = 0; i < 18; ++i) { tippe(52, 96); ueberlauf(lv_screen_active(), "Rechteck"); }
    SOLL(recht_hz == 10); foto("m14-rechteck-10hz");
    int st = stopps; tippe(30, 30); SOLL(stopps == st + 1);

    tippe_text("Geräteinfo"); seite("m15-info"); lauf(5000); tippe(30, 30); lauf(5000); /* Zeitgeber muss weg sein */
    tippe_text("Alles zurücksetzen"); seite("m16-alles"); tippe(350, 420);
    SOLL(profil_anzahl() == 1 && licht_prozent() == 100 && licht_jetzt == 100);
    tippe(30, 30); seite("m17-liste");
    SOLL(suche(lv_screen_active(), "Zufall"));
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    lv_init();
    lv_tick_set_cb(tick);
    lv_display_t *d = lv_display_create(480, 480);
    lv_display_set_color_format(d, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(d, puffer, NULL, sizeof puffer, LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(d, spuelen);
    lv_indev_t *t = lv_indev_create();
    lv_indev_set_type(t, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(t, lesen);
    fortschritt_init();
    fortschritt_merken(0, 1); fortschritt_merken(0, 2); fortschritt_merken(1, 1);
    ui_start(&hardware);
    lauf(200);
    foto("01-liste");

    tippe(230, 85);                   /* Mittel */
    tippe(200, 150);                  /* erste Lektion */
    foto("02-aufgabe");
    TAB(1); foto("03-einstellen");
    TAB(2); foto("04-bild");
    tippe(350, 80); foto("05-bild-detail");
    TAB(3); foto("06-pruefen");
    tippe(200, 100); foto("07-eingabe");
    tippe(60, 160); tippe(60, 160); tippe(410, 80); foto("08-eingabe-khz");
    tippe(350, 440); foto("09-falsch"); /* OK */
    tippe(200, 380); foto("10-loesung");
    tippe(30, 30);                    /* zurück */
    ziehe(240, 440, 140); foto("11-liste-gerollt");

    /* Alle Lektionen und Stufen durchgehen: Absturz, Überlauf, Bilder */
    for (int st = 1; st <= 3; ++st) for (int id = 0; id < SCOPEBUDDY_LESSON_COUNT; ++id) {
        lv_obj_clean(lv_screen_active()); lauf(20);
        ui_start(&hardware); lauf(30);
        tippe(80 + (st - 1) * 154, 85);
        lv_obj_t *s = lv_screen_active();
        lv_obj_t *liste = NULL;
        for (uint32_t i = 0; i < lv_obj_get_child_count(s); ++i)
            if (lv_obj_get_child_count(lv_obj_get_child(s, (int32_t)i)) > 20) liste = lv_obj_get_child(s, (int32_t)i);
        if (!liste) { printf("Liste fehlt\n"); return 1; }
        lv_obj_send_event(lv_obj_get_child(liste, id), LV_EVENT_CLICKED, NULL); lauf(60);
        const char *titel = scopebuddy_lesson_at((size_t)id)->title;
        for (int b = 0; b < 4; ++b) {
            TAB(b); ueberlauf(lv_screen_active(), titel);
            if (st == 2) { char n[32]; snprintf(n, sizeof n, "l%02d-%d", id, b); foto(n); }
            if (b == 2) { tippe(350, 80); if (st == 2) { char n[32]; snprintf(n, sizeof n, "l%02d-2d", id); foto(n); } }
        }
        for (int i = 0; i < 3; ++i) { /* jede Eingabe öffnen und abbrechen */
            tippe(200, 100 + i * 96); ueberlauf(lv_screen_active(), titel); tippe(100, 440); TAB(3);
        }
        tippe(200, 380); ueberlauf(lv_screen_active(), titel);
        if (st == 2) { char n[32]; snprintf(n, sizeof n, "l%02d-4", id); foto(n); }
    }
    menue_pruefen();
    printf("%d Signale gestartet, %d gestoppt, %d Fehler\n", starts, stopps, fehler);
    return fehler ? 1 : 0;
}
