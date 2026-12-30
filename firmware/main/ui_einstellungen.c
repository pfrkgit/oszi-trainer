/* Zahnrad-Menü: Profile, Display, Hilfen, Rechteck-Test, Geräteinfo, Zurücksetzen */
#include <stdio.h>
#include <string.h>
#include "einstellhilfe.h"
#include "fortschritt.h"
#include "ui_teile.h"

#define FLAECHE_H (LCD_HOEHE - KOPF_H)
#define STUFEN_ALLE (SCOPEBUDDY_LESSON_COUNT * 3)

static lv_obj_t *fenster; /* Namenseingabe oder Rückfrage über der Seite */
static int32_t menue_y;

static void zeige_profile(void *unbenutzt);
static void zeige_rechteck(void *unbenutzt);
static void zeige_info(void *unbenutzt);

/* ---------- Bausteine ---------- */

static void bei_seite(lv_event_t *e) { lv_async_call((lv_async_cb_t)lv_event_get_user_data(e), NULL); }

static void kopf(const char *titel, lv_async_cb_t zurueck)
{
    seite_leeren();
    fenster = NULL;
    knopf(wurzel, 6, 6, 52, 46, F_KNOPF, S_ZURUECK, bei_seite, (intptr_t)zurueck);
    schrift_bei(wurzel, 72, 14, GROSS, F_TEXT, titel);
}

static void bei_menue_rollen(lv_event_t *e) { menue_y = lv_obj_get_scroll_y(lv_event_get_target_obj(e)); }

static lv_obj_t *rollfeld(int h)
{
    lv_obj_t *l = kasten(wurzel, 0, KOPF_H, LCD_BREITE, h, F_GRUND, 0);
    lv_obj_set_scrollable(l, true);
    lv_obj_set_scroll_dir(l, LV_DIR_VER);
    return l;
}

static lv_obj_t *karte(lv_obj_t *in, int *y, int h, const char *titel, const char *unter)
{
    lv_obj_t *k = kasten(in, 12, *y, 456, h, F_KARTE, 10);
    schrift_bei(k, 14, 10, NORMAL, F_TEXT, titel);
    if (unter) schrift_bei(k, 14, 38, KLEIN, F_GRAU, unter);
    *y += h + 8;
    return k;
}

static void karte_klickbar(lv_obj_t *k, lv_event_cb_t bei_klick, intptr_t wert)
{
    lv_obj_set_clickable(k, true);
    lv_obj_set_style_bg_color(k, lv_color_hex(F_AKZENT), LV_STATE_PRESSED);
    lv_obj_add_event_cb(k, bei_klick, LV_EVENT_CLICKED, (void *)wert);
}

static void weiter_zeile(lv_obj_t *in, int *y, const char *titel, const char *unter, lv_async_cb_t seite)
{
    lv_obj_t *k = karte(in, y, 66, titel, unter);
    karte_klickbar(k, bei_seite, (intptr_t)seite);
    lv_obj_align(schrift(k, NORMAL, F_GRAU, S_WEITER), LV_ALIGN_RIGHT_MID, -14, 0);
}

static void fenster_zu(void *unbenutzt)
{
    (void)unbenutzt;
    if (fenster) lv_obj_delete(fenster);
    fenster = NULL;
}

static void bei_abbruch(lv_event_t *e) { (void)e; lv_async_call(fenster_zu, NULL); }

static lv_obj_t *fenster_auf(const char *titel)
{
    if (fenster) lv_obj_delete(fenster);
    fenster = kasten(wurzel, 0, 0, LCD_BREITE, LCD_HOEHE, F_GRUND, 0);
    lv_obj_set_clickable(fenster, true); /* nichts darunter anklickbar */
    schrift_bei(fenster, 16, 14, NORMAL, F_TEXT, titel);
    return fenster;
}

static void rueckfrage(const char *titel, const char *text, const char *ja, lv_event_cb_t bei_ja)
{
    lv_obj_t *f = fenster_auf(titel);
    lv_obj_t *l = schrift_bei(f, 16, 70, NORMAL, F_GRAU, text);
    lv_obj_set_width(l, 448);
    knopf(f, 12, 390, 222, 72, F_KNOPF, "Abbruch", bei_abbruch, 0);
    knopf(f, 246, 390, 222, 72, F_WARNUNG, ja, bei_ja, 0);
}

/* ---------- Display ---------- */

static bool dunkel;
static lv_obj_t *decke; /* fängt die Berührung ab, die das Display weckt */

static void bei_wecken(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) {
        dienste->licht(licht_prozent());
    } else { /* erst beim Loslassen, sonst löst der Finger darunter etwas aus */
        dunkel = false;
        lv_obj_delete_async(decke);
        decke = NULL;
    }
}

static void ruhe_pruefen(lv_timer_t *t)
{
    (void)t;
    uint32_t grenze = ruhe_minuten() * 60000U;
    if (dunkel || !grenze || lv_display_get_inactive_time(NULL) < grenze) return;
    dunkel = true;
    decke = lv_obj_create(lv_layer_sys());
    lv_obj_remove_style_all(decke);
    lv_obj_set_size(decke, LCD_BREITE, LCD_HOEHE);
    lv_obj_set_clickable(decke, true);
    lv_obj_add_event_cb(decke, bei_wecken, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(decke, bei_wecken, LV_EVENT_RELEASED, NULL);
    dienste->licht(0);
}

void einstellungen_start(void)
{
    static lv_timer_t *timer;
    if (!timer) timer = lv_timer_create(ruhe_pruefen, 500, NULL);
}

static void bei_licht(lv_event_t *e)
{
    lv_obj_t *s = lv_event_get_target_obj(e);
    int32_t p = lv_slider_get_value(s);
    dienste->licht((uint8_t)p);
    lv_label_set_text_fmt((lv_obj_t *)lv_event_get_user_data(e), "%d %%", (int)p);
    if (lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED) licht_setzen((uint8_t)p); /* nur einmal speichern */
}

static void bei_ruhe(lv_event_t *e)
{
    ruhe_setzen((uint8_t)wert_von(e));
    lv_async_call(zeige_einstellungen, NULL);
}

/* ---------- Hauptseite ---------- */

static void bei_kabel(lv_event_t *e)
{
    kabel_setzen((kabel_t)wert_von(e));
    lv_async_call(zeige_einstellungen, NULL);
}

static void bei_hilfen(lv_event_t *e)
{
    (void)e;
    hilfen_setzen(!hilfen_an());
    lv_async_call(zeige_einstellungen, NULL);
}

static void bei_alles_ja(lv_event_t *e)
{
    (void)e;
    alles_zuruecksetzen();
    dienste->licht(licht_prozent());
    menue_y = 0;
    lv_async_call(zeige_einstellungen, NULL);
}

static void bei_alles(lv_event_t *e)
{
    (void)e;
    rueckfrage("Alles zurücksetzen?",
               "Alle Profile und ihr Fortschritt werden gelöscht, die Einstellungen auf den Anfang gestellt.\n\n"
               "Das lässt sich nicht rückgängig machen.", "Alles löschen", bei_alles_ja);
}

void zeige_einstellungen(void *unbenutzt)
{
    (void)unbenutzt;
    int32_t stelle = menue_y;
    kopf("Einstellungen", zeige_liste);
    lv_obj_t *l = rollfeld(FLAECHE_H);
    lv_obj_add_event_cb(l, bei_menue_rollen, LV_EVENT_SCROLL, NULL);
    int y = 0;
    char t[80];

    int aktiv = profil_aktiv();
    snprintf(t, sizeof(t), "%s, %d von %d Stufen gelöst", profil_name(aktiv), profil_geloest(aktiv), STUFEN_ALLE);
    weiter_zeile(l, &y, "Profile", t, zeige_profile);
    weiter_zeile(l, &y, "Rechteck-Test", "Einfaches Signal frei einstellen", zeige_rechteck);

    lv_obj_t *k = karte(l, &y, 126, "Messkabel", "Womit du misst. Danach richten sich die Hinweise.");
    static const struct { kabel_t art; const char *name; } kabelarten[] = {
        { KABEL_KLEMMEN, "Klemmen" }, { KABEL_TASTKOPF_1, "Tastk. 1×" }, { KABEL_TASTKOPF_10, "Tastk. 10×" } };
    for (int i = 0; i < 3; ++i) {
        knopf(k, 12 + i * 146, 68, 140, 46, kabel() == kabelarten[i].art ? F_AKZENT : F_KNOPF, kabelarten[i].name, bei_kabel, kabelarten[i].art);
    }

    k = karte(l, &y, 92, "Helligkeit", NULL);
    snprintf(t, sizeof(t), "%d %%", licht_prozent());
    lv_obj_t *wert = schrift(k, NORMAL, F_GRAU, t);
    lv_obj_align(wert, LV_ALIGN_TOP_RIGHT, -14, 10);
    lv_obj_t *s = lv_slider_create(k);
    lv_obj_set_pos(s, 30, 56);
    lv_obj_set_size(s, 396, 14);
    lv_obj_set_ext_click_area(s, 16);
    lv_slider_set_range(s, LICHT_MIN, 100);
    lv_slider_set_value(s, licht_prozent(), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s, lv_color_hex(F_KNOPF), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s, lv_color_hex(F_AKZENT), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s, lv_color_hex(F_TEXT), LV_PART_KNOB);
    lv_obj_set_style_pad_all(s, 8, LV_PART_KNOB);
    lv_obj_add_event_cb(s, bei_licht, LV_EVENT_VALUE_CHANGED, wert);
    lv_obj_add_event_cb(s, bei_licht, LV_EVENT_RELEASED, wert);
    lv_obj_add_event_cb(s, bei_licht, LV_EVENT_PRESS_LOST, wert);

    k = karte(l, &y, 126, "Display ausschalten", "Nach dieser Ruhezeit. Antippen weckt es wieder.");
    static const struct { uint8_t min; const char *name; } zeiten[] = { { 0, "Nie" }, { 5, "5 min" }, { 15, "15 min" }, { 30, "30 min" } };
    for (int i = 0; i < 4; ++i) {
        knopf(k, 12 + i * 109, 68, 104, 46, ruhe_minuten() == zeiten[i].min ? F_AKZENT : F_KNOPF, zeiten[i].name, bei_ruhe, zeiten[i].min);
    }

    k = karte(l, &y, 88, "Hilfen zeigen", "„Einstellen“ und „Bild“ in den Aufgaben.\nGilt nur für das gewählte Profil.");
    knopf(k, 366, 21, 78, 46, hilfen_an() ? F_AKZENT : F_KNOPF, hilfen_an() ? "An" : "Aus", bei_hilfen, 0);

    weiter_zeile(l, &y, "Geräteinfo", "Firmware, Chiptemperatur, Bausteine", zeige_info);
    knopf(l, 12, y, 456, 56, F_WARNUNG, "Alles zurücksetzen", bei_alles, 0);
    kasten(l, 0, y + 56, 10, 10, F_GRUND, 0);
    lv_obj_update_layout(l);
    lv_obj_scroll_to_y(l, stelle, LV_ANIM_OFF);
}

/* ---------- Namen eingeben ---------- */

static char name_text[PROFIL_NAME_BYTE];
static lv_obj_t *name_feld;
static bool name_neu; /* neues Profil anlegen statt umbenennen */

static int zeichen_anzahl(const char *t)
{
    int n = 0;
    for (; *t; ++t) if (((unsigned char)*t & 0xC0) != 0x80) ++n;
    return n;
}

static void name_zeigen(void)
{
    lv_label_set_text(name_feld, name_text[0] ? name_text : "Name");
    lv_obj_set_style_text_color(name_feld, lv_color_hex(name_text[0] ? F_TEXT : 0x66758F), 0);
}

static void name_fertig(void)
{
    size_t n = strlen(name_text);
    while (n && name_text[n - 1] == ' ') name_text[--n] = 0;
    if (!n) return;
    if (name_neu) profil_neu(name_text);
    else profil_umbenennen(profil_aktiv(), name_text);
    lv_async_call(zeige_profile, NULL);
}

static void bei_buchstabe(lv_event_t *e)
{
    lv_obj_t *m = lv_event_get_target_obj(e);
    uint32_t nr = lv_buttonmatrix_get_selected_button(m);
    if (nr == LV_BUTTONMATRIX_BUTTON_NONE) return;
    const char *t = lv_buttonmatrix_get_button_text(m, nr);
    size_t n = strlen(name_text);
    if (!strcmp(t, "Abbruch")) { lv_async_call(fenster_zu, NULL); return; }
    if (!strcmp(t, "OK")) { name_fertig(); return; }
    if (!strcmp(t, S_LOESCHEN)) {
        while (n && ((unsigned char)name_text[n - 1] & 0xC0) == 0x80) --n; /* Umlaut: zwei Byte */
        if (n) name_text[n - 1] = 0;
    } else if (zeichen_anzahl(name_text) < PROFIL_NAME_ZEICHEN) {
        if (!strcmp(t, "Leer")) {
            if (n && name_text[n - 1] != ' ') strcat(name_text, " ");
        } else {
            char z[3] = { t[0], t[1], 0 };
            if (n && name_text[n - 1] != ' ') { /* nur der Wortanfang wird groß */
                if (z[0] >= 'A' && z[0] <= 'Z') z[0] += 32;
                else if (z[1]) z[1] += 32; /* Ä Ö Ü */
            }
            strcat(name_text, z);
        }
    }
    name_zeigen();
}

static void name_eingeben(bool neu)
{
    static const char *const tasten[] = {
        "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "\n",
        "Q", "W", "E", "R", "T", "Z", "U", "I", "O", "P", "\n",
        "A", "S", "D", "F", "G", "H", "J", "K", "L", "Ö", "\n",
        "Y", "X", "C", "V", "B", "N", "M", "Ä", "Ü", S_LOESCHEN, "\n",
        "Abbruch", "Leer", "OK", "" };
    name_neu = neu;
    snprintf(name_text, sizeof(name_text), "%s", neu ? "" : profil_name(profil_aktiv()));
    lv_obj_t *f = fenster_auf(neu ? "Neues Profil" : "Profil umbenennen");
    lv_obj_t *k = kasten(f, 12, 52, 456, 60, F_KARTE, 10);
    name_feld = schrift(k, GROSS, F_TEXT, "");
    lv_obj_align(name_feld, LV_ALIGN_LEFT_MID, 16, 0);
    name_zeigen();
    tastenfeld(f, tasten, NORMAL, 124, 350, bei_buchstabe);
}

/* ---------- Profile ---------- */

static void bei_profil(lv_event_t *e)
{
    profil_waehlen((int)wert_von(e));
    lv_async_call(zeige_profile, NULL);
}

static void bei_profil_neu(lv_event_t *e) { (void)e; name_eingeben(true); }
static void bei_umbenennen(lv_event_t *e) { (void)e; name_eingeben(false); }

static void bei_leeren_ja(lv_event_t *e)
{
    (void)e;
    profil_zuruecksetzen(profil_aktiv());
    lv_async_call(zeige_profile, NULL);
}

static void bei_loeschen_ja(lv_event_t *e)
{
    (void)e;
    profil_loeschen(profil_aktiv());
    lv_async_call(zeige_profile, NULL);
}

static void bei_leeren(lv_event_t *e)
{
    (void)e;
    char t[160];
    snprintf(t, sizeof(t), "Der Fortschritt von „%s“ wird gelöscht (%d Stufen gelöst). Das Profil selbst bleibt.",
             profil_name(profil_aktiv()), profil_geloest(profil_aktiv()));
    rueckfrage("Fortschritt zurücksetzen?", t, "Zurücksetzen", bei_leeren_ja);
}

static void bei_loeschen(lv_event_t *e)
{
    (void)e;
    char t[160];
    snprintf(t, sizeof(t), "„%s“ wird mit seinem Fortschritt gelöscht (%d Stufen gelöst).",
             profil_name(profil_aktiv()), profil_geloest(profil_aktiv()));
    rueckfrage("Profil löschen?", t, "Löschen", bei_loeschen_ja);
}

static void zeige_profile(void *unbenutzt)
{
    (void)unbenutzt;
    kopf("Profile", zeige_einstellungen);
    lv_obj_t *l = rollfeld(FLAECHE_H - 96);
    int y = 0;
    for (int i = 0; i < profil_anzahl(); ++i) {
        char t[40];
        bool aktiv = i == profil_aktiv();
        snprintf(t, sizeof(t), "%d von %d Stufen gelöst", profil_geloest(i), STUFEN_ALLE);
        lv_obj_t *k = karte(l, &y, 66, profil_name(i), t);
        karte_klickbar(k, bei_profil, i);
        if (aktiv) {
            lv_obj_set_style_border_width(k, 2, 0);
            lv_obj_set_style_border_color(k, lv_color_hex(F_AKZENT), 0);
            lv_obj_align(schrift(k, NORMAL, F_GUT, S_HAKEN), LV_ALIGN_RIGHT_MID, -14, 0);
        }
    }
    if (profil_anzahl() < PROFILE_MAX) knopf(l, 12, y, 456, 56, F_KNOPF, "Neues Profil", bei_profil_neu, 0);

    char t[60];
    snprintf(t, sizeof(t), "Gewähltes Profil: %s", profil_name(profil_aktiv()));
    schrift_bei(wurzel, 16, 392, KLEIN, F_GRAU, t);
    bool loeschbar = profil_anzahl() > 1;
    int b = loeschbar ? 164 : 225;
    knopf(wurzel, 12, 418, b, 52, F_KNOPF, "Umbenennen", bei_umbenennen, 0);
    knopf(wurzel, 12 + b + 6, 418, b, 52, F_WARNUNG, "Zurücksetzen", bei_leeren, 0);
    if (loeschbar) knopf(wurzel, 352, 418, 116, 52, F_WARNUNG, "Löschen", bei_loeschen, 0);
}

/* ---------- Rechteck-Test ---------- */

static const uint32_t frequenzen[] = { 10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000, 50000,
                                       100000, 200000, 500000, 1000000 };
#define FREQUENZEN (int)(sizeof(frequenzen) / sizeof(frequenzen[0]))
static int frequenz_nr = 6; /* 1 kHz */
static uint8_t tastgrad = 50; /* 25, 50 und 75 % gibt die PWM bei jeder Frequenz genau aus */

static void rechteck_an(void)
{
    if (dienste->rechteck(frequenzen[frequenz_nr], tastgrad) != ESP_OK) ui_meldung("Das Signal konnte nicht gestartet werden.");
}

static void rechteck_zurueck(void *unbenutzt)
{
    dienste->signal_stopp();
    zeige_einstellungen(unbenutzt);
}

static void bei_frequenz(lv_event_t *e)
{
    int n = frequenz_nr + (int)wert_von(e);
    if (n < 0 || n >= FREQUENZEN) return;
    frequenz_nr = n;
    lv_async_call(zeige_rechteck, NULL);
}

static void bei_tastgrad(lv_event_t *e)
{
    tastgrad = (uint8_t)wert_von(e);
    lv_async_call(zeige_rechteck, NULL);
}

static void messzeile(lv_obj_t *k, int nr, const char *name, uint32_t farbe, const char *wert)
{
    schrift_bei(k, 14, 12 + nr * 28, KLEIN, F_GRAU, name);
    schrift_bei(k, 170, 9 + nr * 28, NORMAL, farbe, wert);
}

static void zeige_rechteck(void *unbenutzt)
{
    (void)unbenutzt;
    rechteck_an();
    kopf("Rechteck-Test", rechteck_zurueck);
    uint32_t f = frequenzen[frequenz_nr];
    double periode = 1e6 / f;
    char t[64], u[24];

    lv_obj_t *k = knopf(wurzel, 12, 64, 80, 64, frequenz_nr ? F_KNOPF : F_KARTE, "−", bei_frequenz, -1);
    lv_obj_set_style_text_font(lv_obj_get_child(k, 0), GROSS, 0);
    k = knopf(wurzel, 388, 64, 80, 64, frequenz_nr < FREQUENZEN - 1 ? F_KNOPF : F_KARTE, "+", bei_frequenz, 1);
    lv_obj_set_style_text_font(lv_obj_get_child(k, 0), GROSS, 0);
    k = kasten(wurzel, 100, 64, 280, 64, F_KARTE, 10);
    if (f >= 1000000) snprintf(t, sizeof(t), "%u MHz", (unsigned)(f / 1000000));
    else if (f >= 1000) snprintf(t, sizeof(t), "%u kHz", (unsigned)(f / 1000));
    else snprintf(t, sizeof(t), "%u Hz", (unsigned)f);
    lv_obj_center(schrift(k, GROSS, F_TEXT, t));

    for (int i = 0; i < 3; ++i) {
        int p = 25 + i * 25;
        snprintf(t, sizeof(t), "%d %% HIGH", p);
        knopf(wurzel, 12 + i * 154, 138, 148, 48, tastgrad == p ? F_AKZENT : F_KNOPF, t, bei_tastgrad, p);
    }

    /* Zeitbasis in Schritten 1-2-5, sodass eine Periode 4 oder 5 Teile breit ist */
    double teil = 0.01;
    for (int i = 0; teil < periode / 5 * 0.999; ++i) teil *= i % 3 == 1 ? 2.5 : 2;
    k = kasten(wurzel, 12, 196, 456, 182, F_KARTE, 10);
    eh_zeit_text(periode, u, sizeof(u));
    messzeile(k, 0, "Periodendauer", F_TEXT, u);
    eh_zeit_text(periode * tastgrad / 100, u, sizeof(u));
    messzeile(k, 1, "HIGH-Zeit", F_TEXT, u);
    eh_zeit_text(teil, u, sizeof(u));
    snprintf(t, sizeof(t), "%s je Teil", u);
    messzeile(k, 2, "Zeitbasis", F_TEXT, t);
    messzeile(k, 3, "Spannung", F_TEXT, "0 bis 3,3 V, 1 V je Teil");
    messzeile(k, 4, "Trigger", F_CH1, "CH1 steigend, 1,65 V");
    messzeile(k, 5, "Ausgänge", F_TEXT, NAME_CH1 " und " NAME_CH2 " gleich");
    static const char *const hinweise[KABEL_ANZAHL] = {
        [KABEL_TASTKOPF_10] = "Tastkopf abgleichen: Tastkopf auf 10×, hier 1 kHz und 50 % wählen. An der Schraube am "
                              "Tastkopf drehen, bis die Ecken des Rechtecks gerade sind.",
        [KABEL_TASTKOPF_1] = "Schalter am Tastkopf und Probe im Kanalmenü des Oszilloskops auf 1×. "
                             "Abgleichen lässt sich der Tastkopf nur bei 10×.",
        [KABEL_KLEMMEN] = "Rote Klemme an " NAME_CH1 " oder " NAME_CH2 ", schwarze an GND, Probe im Kanalmenü auf 1×. "
                          "Bei hohen Frequenzen sind kleine Zacken an den Ecken normal.",
    };
    lv_obj_t *h = schrift_bei(wurzel, 16, 388, KLEIN, F_GRAU, hinweise[kabel()]);
    lv_obj_set_width(h, 448);
}

/* ---------- Geräteinfo ---------- */

static void temperatur_zeigen(lv_timer_t *t)
{
    lv_obj_t *l = lv_timer_get_user_data(t);
    float grad;
    char zahl[16];
    if (!dienste->chip_temperatur(&grad)) { lv_label_set_text(l, "nicht verfügbar"); return; }
    snprintf(zahl, sizeof(zahl), "%d °C", (int)(grad + (grad < 0 ? -0.5f : 0.5f)));
    lv_label_set_text(l, zahl);
}

static void bei_temperatur_weg(lv_event_t *e) { lv_timer_delete(lv_event_get_user_data(e)); }

static void zeige_info(void *unbenutzt)
{
    (void)unbenutzt;
    kopf("Geräteinfo", zeige_einstellungen);
    int y = KOPF_H;
    karte(wurzel, &y, 66, "Firmware", dienste->fassung);
    lv_obj_t *k = karte(wurzel, &y, 88, "Chiptemperatur", "Gemessen im ESP32-S3. Er heizt sich selbst auf,\ndas ist nicht die Raumtemperatur.");
    lv_obj_t *l = schrift(k, NORMAL, F_TEXT, "");
    lv_obj_align(l, LV_ALIGN_TOP_RIGHT, -14, 10);
    lv_timer_t *t = lv_timer_create(temperatur_zeigen, 2000, l);
    lv_obj_add_event_cb(l, bei_temperatur_weg, LV_EVENT_DELETE, t);
    temperatur_zeigen(t);
    karte(wurzel, &y, 66, "I2C-Bausteine", dienste->i2c_bausteine());
    karte(wurzel, &y, 66, "Messanschlüsse", "CH1 = " NAME_CH1 ", CH2 = " NAME_CH2 ", Masse = GND");
    karte(wurzel, &y, 66, "Board", "Guition ESP32-4848S040");
}
