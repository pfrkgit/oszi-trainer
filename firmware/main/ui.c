/* Oberfläche für 480 × 480 mit Touch */
#include "ui.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "einstellhilfe.h"
#include "esp_random.h"
#include "fortschritt.h"
#include "ui_teile.h"

#define TAB_H 64
#define INHALT_H (LCD_HOEHE - KOPF_H - TAB_H)

typedef enum { TAB_AUFGABE, TAB_EINSTELLEN, TAB_BILD, TAB_PRUEFEN, TAB_ANZAHL } tab_t;
typedef enum { OFFEN, RICHTIG, ZU_HOCH, ZU_NIEDRIG, FALSCH, GEZEIGT } antwort_t;

const ui_dienste_t *dienste;
lv_obj_t *wurzel;
static lv_obj_t *inhalt, *eingabe_fenster;
static uint8_t stufe = 1;
static int32_t liste_y;
static tab_t tab;
static uint8_t detail;
static scope_lesson_instance_t aufgabe;
static einstellhilfe_t hilfe;
static antwort_t antwort[SCOPEBUDDY_MAX_MEASUREMENTS];
static char eingegeben[SCOPEBUDDY_MAX_MEASUREMENTS][32];

static const char *const stufen[] = { "Leicht", "Mittel", "Schwer" };

static void zeige_aufgabe(void *unbenutzt);
static void zeige_tab(void *unbenutzt);

/* ---------- Bausteine ---------- */

lv_obj_t *kasten(lv_obj_t *in, int x, int y, int b, int h, uint32_t farbe, int radius)
{
    lv_obj_t *o = lv_obj_create(in);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, b, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(farbe), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_set_scrollable(o, false);
    return o;
}

lv_obj_t *schrift(lv_obj_t *in, const lv_font_t *art, uint32_t farbe, const char *inhalt_text)
{
    lv_obj_t *l = lv_label_create(in);
    lv_obj_set_style_text_font(l, art, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(farbe), 0);
    lv_label_set_text(l, inhalt_text);
    return l;
}

lv_obj_t *schrift_bei(lv_obj_t *in, int x, int y, const lv_font_t *art, uint32_t farbe, const char *t)
{
    lv_obj_t *l = schrift(in, art, farbe, t);
    lv_obj_set_pos(l, x, y);
    return l;
}

lv_obj_t *knopf(lv_obj_t *in, int x, int y, int b, int h, uint32_t farbe, const char *t,
                lv_event_cb_t bei_klick, intptr_t wert)
{
    lv_obj_t *k = kasten(in, x, y, b, h, farbe, 10);
    lv_obj_set_clickable(k, true);
    lv_obj_set_style_bg_color(k, lv_color_hex(F_AKZENT), LV_STATE_PRESSED);
    lv_obj_center(schrift(k, NORMAL, F_TEXT, t));
    lv_obj_add_event_cb(k, bei_klick, LV_EVENT_CLICKED, (void *)wert);
    return k;
}

lv_obj_t *tastenfeld(lv_obj_t *in, const char *const *tasten, const lv_font_t *art, int y, int h, lv_event_cb_t bei_taste)
{
    lv_obj_t *t = lv_buttonmatrix_create(in);
    lv_buttonmatrix_set_map(t, tasten);
    lv_obj_set_pos(t, 6, y);
    lv_obj_set_size(t, 468, h);
    lv_obj_set_style_bg_opa(t, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(t, 0, 0);
    lv_obj_set_style_pad_all(t, 6, 0);
    lv_obj_set_style_pad_gap(t, art == GROSS ? 8 : 5, 0);
    lv_obj_set_style_text_font(t, art, LV_PART_ITEMS);
    lv_obj_set_style_text_color(t, lv_color_hex(F_TEXT), LV_PART_ITEMS);
    lv_obj_set_style_bg_color(t, lv_color_hex(F_KNOPF), LV_PART_ITEMS);
    lv_obj_set_style_bg_color(t, lv_color_hex(F_AKZENT), (lv_style_selector_t)LV_PART_ITEMS | (lv_style_selector_t)LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(t, 0, LV_PART_ITEMS);
    lv_obj_set_style_radius(t, art == GROSS ? 10 : 7, LV_PART_ITEMS);
    lv_obj_add_event_cb(t, bei_taste, LV_EVENT_VALUE_CHANGED, NULL);
    return t;
}

intptr_t wert_von(lv_event_t *e) { return (intptr_t)lv_event_get_user_data(e); }

void seite_leeren(void)
{
    lv_obj_clean(wurzel);
    inhalt = NULL;
    eingabe_fenster = NULL;
}

/* ---------- Aufgabe erzeugen ---------- */

static void neues_signal(scope_lesson_id_t id)
{
    uint32_t alt = aufgabe.lesson && aufgabe.lesson->id == id ? aufgabe.signature : 0;
    esp_err_t e = ESP_OK;
    for (int i = 0; i < 10; ++i) {
        e = scopebuddy_generate_lesson(id, stufe, &aufgabe);
        if (e != ESP_OK || aufgabe.signature != alt) break;
    }
    if (e == ESP_OK) e = dienste->signal_start(&aufgabe.signal);
    einstellhilfe_berechnen(&aufgabe, &hilfe);
    memset(antwort, 0, sizeof(antwort));
    memset(eingegeben, 0, sizeof(eingegeben));
    detail = 0;
    if (e != ESP_OK) ui_meldung("Das Signal konnte nicht gestartet werden.\nBitte Gerät neu starten.");
}

static void bei_lektion(lv_event_t *e)
{
    tab = TAB_AUFGABE;
    neues_signal((scope_lesson_id_t)wert_von(e));
    lv_async_call(zeige_aufgabe, NULL);
}

static void bei_zufall(lv_event_t *e)
{
    (void)e;
    tab = TAB_AUFGABE;
    neues_signal((scope_lesson_id_t)(esp_random() % SCOPEBUDDY_LESSON_COUNT));
    lv_async_call(zeige_aufgabe, NULL);
}

static void bei_neu(lv_event_t *e)
{
    (void)e;
    tab = TAB_AUFGABE;
    neues_signal(aufgabe.lesson->id);
    lv_async_call(zeige_aufgabe, NULL);
}

static void bei_zurueck(lv_event_t *e)
{
    (void)e;
    dienste->signal_stopp();
    lv_async_call(zeige_liste, NULL);
}

/* ---------- Liste ---------- */

static void bei_stufe(lv_event_t *e)
{
    stufe = (uint8_t)wert_von(e);
    lv_async_call(zeige_liste, NULL);
}

static void bei_zahnrad(lv_event_t *e)
{
    (void)e;
    lv_async_call(zeige_einstellungen, NULL);
}

static void bei_rollen(lv_event_t *e)
{
    liste_y = lv_obj_get_scroll_y(lv_event_get_target_obj(e));
}

void zeige_liste(void *unbenutzt)
{
    (void)unbenutzt;
    int32_t y = liste_y;
    seite_leeren();
    schrift_bei(wurzel, 16, 3, GROSS, F_TEXT, "Oszi-Trainer");
    schrift_bei(wurzel, 17, 37, KLEIN, F_GRAU, profil_name(profil_aktiv()));
    knopf(wurzel, 292, 8, 112, 46, F_AKZENT, "Zufall", bei_zufall, 0);
    knopf(wurzel, 412, 8, 56, 46, F_KNOPF, S_ZAHNRAD, bei_zahnrad, 0);
    for (int i = 0; i < 3; ++i) {
        knopf(wurzel, 12 + i * 154, 62, 148, 46, stufe == i + 1 ? F_AKZENT : F_KNOPF, stufen[i], bei_stufe, i + 1);
    }
    lv_obj_t *liste = kasten(wurzel, 0, 116, LCD_BREITE, LCD_HOEHE - 116, F_GRUND, 0);
    lv_obj_set_scrollable(liste, true);
    lv_obj_set_scroll_dir(liste, LV_DIR_VER);
    lv_obj_add_event_cb(liste, bei_rollen, LV_EVENT_SCROLL, NULL);
    for (size_t i = 0; i < scopebuddy_lesson_count(); ++i) {
        const scope_lesson_definition_t *l = scopebuddy_lesson_at(i);
        lv_obj_t *z = kasten(liste, 12, (int)i * 78, 456, 70, F_KARTE, 10);
        lv_obj_set_clickable(z, true);
        lv_obj_set_style_bg_color(z, lv_color_hex(F_AKZENT), LV_STATE_PRESSED);
        lv_obj_add_event_cb(z, bei_lektion, LV_EVENT_CLICKED, (void *)(intptr_t)l->id);
        schrift_bei(z, 14, 10, NORMAL, F_TEXT, l->title);
        lv_obj_t *s = schrift_bei(z, 14, 40, KLEIN, F_GRAU, l->summary);
        lv_obj_set_width(s, 430);
        lv_label_set_long_mode(s, LV_LABEL_LONG_MODE_DOTS);
        uint8_t fertig = fortschritt_lesen(l->id);
        for (int d = 0; d < 3; ++d) {
            kasten(z, 384 + d * 22, 15, 14, 14, fertig >> d & 1 ? F_GUT : F_KNOPF, 7);
        }
    }
    kasten(liste, 0, (int)scopebuddy_lesson_count() * 78, 10, 4, F_GRUND, 0);
    lv_obj_update_layout(liste);
    lv_obj_scroll_to_y(liste, y, LV_ANIM_OFF);
}

/* ---------- Reiter Aufgabe ---------- */

static void kanal_namen(const char **ch1, const char **ch2)
{
    *ch1 = "Signal"; *ch2 = "";
    switch (aufgabe.lesson->id) {
    case SCOPE_LESSON_TRIGGER_RESPONSE: *ch1 = "Trigger"; *ch2 = "Antwort"; break;
    case SCOPE_LESSON_PHASE_SHIFT: *ch1 = "Referenz"; *ch2 = "verschoben"; break;
    case SCOPE_LESSON_FREQUENCY_DIVIDER: *ch1 = "Eingang"; *ch2 = "Ausgang"; break;
    case SCOPE_LESSON_ULTRASONIC: *ch1 = "Trigger"; *ch2 = "Echo"; break;
    case SCOPE_LESSON_GATED_PWM: *ch1 = "Freigabe"; *ch2 = "PWM"; break;
    case SCOPE_LESSON_QUADRATURE: *ch1 = "Spur A"; *ch2 = "Spur B"; break;
    case SCOPE_LESSON_SPI: *ch1 = "SCLK"; *ch2 = "MOSI"; break;
    case SCOPE_LESSON_STEPPER: *ch1 = "STEP"; *ch2 = "DIR"; break;
    case SCOPE_LESSON_I2C: *ch1 = "SCL"; *ch2 = "SDA"; break;
    case SCOPE_LESSON_DEADTIME: *ch1 = "High-Side"; *ch2 = "Low-Side"; break;
    default: break;
    }
}

static void tab_aufgabe(void)
{
    lv_obj_t *l = schrift_bei(inhalt, 16, 4, NORMAL, F_TEXT, aufgabe.context);
    lv_obj_set_width(l, 448);
    lv_obj_update_layout(l);
    int y = 4 + lv_obj_get_height(l) + 12;

    const char *ch1, *ch2;
    kanal_namen(&ch1, &ch2);
    bool zwei = aufgabe.lesson->required_channels == 2;
    lv_obj_t *k = kasten(inhalt, 12, y, 456, zwei ? 110 : 80, F_KARTE, 10);
    schrift_bei(k, 14, 12, NORMAL, F_CH1, "CH1");
    schrift_bei(k, 76, 12, NORMAL, F_TEXT, NAME_CH1);
    schrift_bei(k, 190, 12, NORMAL, F_GRAU, ch1);
    int z = 42;
    if (zwei) {
        schrift_bei(k, 14, z, NORMAL, F_CH2, "CH2");
        schrift_bei(k, 76, z, NORMAL, F_TEXT, NAME_CH2);
        schrift_bei(k, 190, z, NORMAL, F_GRAU, ch2);
        z += 30;
    }
    schrift_bei(k, 14, z, NORMAL, F_GRAU, kabel() == KABEL_KLEMMEN ? "Schwarze Klemme an GND" : "Masse der Tastköpfe an GND");
    y += (zwei ? 110 : 80) + 12;

    k = kasten(inhalt, 12, y, 456, 128, F_KARTE, 10);
    schrift_bei(k, 14, 10, KLEIN, F_GRAU, "Miss diese Werte:");
    for (int i = 0; i < aufgabe.measurement_count; ++i) {
        char t[80];
        snprintf(t, sizeof(t), "%d.  %s", i + 1, aufgabe.measurements[i].label);
        schrift_bei(k, 14, 34 + i * 30, NORMAL, F_TEXT, t);
    }
}

/* ---------- Reiter Einstellen ---------- */

static void bei_ansicht(lv_event_t *e)
{
    detail = (uint8_t)wert_von(e);
    lv_async_call(zeige_tab, NULL);
}

static void ansicht_schalter(int y)
{
    knopf(inhalt, 12, y, 224, 44, detail ? F_KNOPF : F_AKZENT, "Überblick", bei_ansicht, 0);
    knopf(inhalt, 244, y, 224, 44, detail ? F_AKZENT : F_KNOPF, "Detail", bei_ansicht, 1);
}

static void zeile(lv_obj_t *in, const char *name, uint32_t farbe, const char *wert, const char *warum)
{
    lv_obj_t *z = kasten(in, 0, 0, 456, LV_SIZE_CONTENT, F_KARTE, 10);
    lv_obj_set_style_pad_all(z, 10, 0);
    schrift_bei(z, 4, 3, KLEIN, F_GRAU, name);
    lv_obj_t *w = schrift_bei(z, 122, 0, NORMAL, farbe, wert);
    lv_obj_set_width(w, 310);
    if (warum && warum[0]) {
        lv_obj_update_layout(w);
        lv_obj_t *g = schrift_bei(z, 122, lv_obj_get_height(w) + 3, KLEIN, F_GRAU, warum);
        lv_obj_set_width(g, 310);
    }
}

static void null_text(double teile, char *aus, size_t n)
{
    char zahl[12];
    eh_zahl_text(fabs(teile), 1, zahl, sizeof(zahl));
    snprintf(aus, n, "1 V je Teil, DC\nNulllinie %s Teile %s der Mitte", zahl, teile < 0 ? "unter" : "über");
}

static void tab_einstellen(void)
{
    ansicht_schalter(0);
    lv_obj_t *l = kasten(inhalt, 12, 52, 460, INHALT_H - 56, F_GRUND, 0);
    lv_obj_set_scrollable(l, true);
    lv_obj_set_scroll_dir(l, LV_DIR_VER);
    lv_obj_set_flex_flow(l, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(l, 8, 0);
    const eh_ansicht_t *a = &hilfe.ansicht[detail];
    char t[96], u[24];

    eh_zeit_text(a->zeit_je_teil_us, u, sizeof(u));
    snprintf(t, sizeof(t), "%s je Teil", u);
    zeile(l, "Zeitbasis", F_TEXT, t, a->zweck);

    uint32_t farbe = hilfe.trigger_kanal ? F_CH2 : F_CH1;
    if (hilfe.puls_kuerzer_us > 0) {
        eh_zeit_text(hilfe.puls_kuerzer_us, u, sizeof(u));
        snprintf(t, sizeof(t), "CH%d, Pulsbreite\nHIGH kürzer als %s\nPegel 1,65 V", hilfe.trigger_kanal + 1, u);
        zeile(l, "Trigger", farbe, t, "Fängt nur die schmalen Pulse. Manche Geräte lösen erst am Pulsende aus.");
    } else {
        snprintf(t, sizeof(t), "CH%d, Flanke %s\nPegel 1,65 V", hilfe.trigger_kanal + 1,
                 hilfe.steigend ? "steigend" : "fallend");
        zeile(l, "Trigger", farbe, t, "Halbe Signalhöhe, das Signal geht von 0 bis 3,3 V.");
    }
    switch (hilfe.modus) {
    case EH_AUTO: zeile(l, "Modus", F_TEXT, "Auto", "Das Signal läuft ständig durch."); break;
    case EH_NORMAL: zeile(l, "Modus", F_TEXT, "Normal", "Das Bild bleibt stehen, bis der Trigger wieder auslöst."); break;
    case EH_EINZEL: zeile(l, "Modus", F_TEXT, "Single (Einzelaufnahme)", "Einmal aufnehmen und in Ruhe messen."); break;
    }
    if (hilfe.holdoff_us > 0) {
        eh_zeit_text(hilfe.holdoff_us, u, sizeof(u));
        zeile(l, "Holdoff", F_TEXT, u, "Überspringt die weiteren Flanken im selben Paket. Sonst springt das Bild.");
    }
    snprintf(t, sizeof(t), "%d Teil%s vom linken Rand", (int)a->trigger_teil, a->trigger_teil > 1 ? "e" : "");
    zeile(l, "Triggerlage", F_TEXT, t, "Horizontal verschieben.");
    null_text(hilfe.nullpunkt[0], t, sizeof(t));
    zeile(l, "CH1", F_CH1, t, "");
    if (aufgabe.lesson->required_channels == 2) {
        null_text(hilfe.nullpunkt[1], t, sizeof(t));
        zeile(l, "CH2", F_CH2, t, "");
    }
    switch (kabel()) {
    case KABEL_KLEMMEN: zeile(l, "Messkabel", F_TEXT, "Klemmen, Probe 1×", "Im Kanalmenü des Oszilloskops einstellen."); break;
    case KABEL_TASTKOPF_1: zeile(l, "Messkabel", F_TEXT, "Tastkopf 1×", "Schalter am Tastkopf und Probe im Kanalmenü auf 1×."); break;
    default: zeile(l, "Messkabel", F_TEXT, "Tastkopf 10×", "Schalter am Tastkopf und Probe im Kanalmenü auf 10×."); break;
    }
}

/* ---------- Reiter Bild ---------- */

#define TEIL_B 44
#define TEIL_H 34
#define BILD_B (EH_TEILE_X * TEIL_B)
#define BILD_H (EH_TEILE_Y * TEIL_H)
static uint8_t spalten[2][BILD_B];

static void rechteck(lv_layer_t *ebene, const lv_area_t *rahmen, int x, int y, int b, int h, uint32_t farbe)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = lv_color_hex(farbe);
    lv_area_t f = { rahmen->x1 + x, rahmen->y1 + y, rahmen->x1 + x + b - 1, rahmen->y1 + y + h - 1 };
    lv_draw_rect(ebene, &d, &f);
}

static int volt_y(int kanal, double volt)
{
    return (int)lround((EH_TEILE_Y / 2.0 - hilfe.nullpunkt[kanal] - volt / EH_VOLT_JE_TEIL) * TEIL_H);
}

static void bild_malen(lv_event_t *e)
{
    lv_obj_t *o = lv_event_get_target_obj(e);
    lv_layer_t *ebene = lv_event_get_layer(e);
    lv_area_t r;
    lv_obj_get_coords(o, &r);
    for (int i = 0; i <= EH_TEILE_X; ++i) {
        rechteck(ebene, &r, i == EH_TEILE_X ? BILD_B - 1 : i * TEIL_B, 0, 1, BILD_H, i == EH_TEILE_X / 2 ? 0x55647F : 0x2B374D);
    }
    for (int i = 0; i <= EH_TEILE_Y; ++i) {
        rechteck(ebene, &r, 0, i == EH_TEILE_Y ? BILD_H - 1 : i * TEIL_H, BILD_B, 1, i == EH_TEILE_Y / 2 ? 0x55647F : 0x2B374D);
    }
    int tx = (int)(hilfe.ansicht[detail].trigger_teil * TEIL_B);
    for (int y = 0; y < BILD_H; y += 8) rechteck(ebene, &r, tx, y, 1, 4, F_TRIGGER);
    int ty = volt_y(hilfe.trigger_kanal, EH_PEGEL_V);
    for (int x = 0; x < BILD_B; x += 8) rechteck(ebene, &r, x, ty, 4, 1, F_TRIGGER);

    for (int k = 0; k < aufgabe.lesson->required_channels; ++k) {
        uint32_t farbe = k ? F_CH2 : F_CH1;
        int oben = volt_y(k, EH_HIGH_V), unten = volt_y(k, 0);
        for (int x = 0; x < BILD_B;) {
            int n = 1;
            while (x + n < BILD_B && spalten[k][x + n] == spalten[k][x]) ++n;
            if (spalten[k][x] == EH_BEIDES) {
                rechteck(ebene, &r, x, oben - 1, n < 2 ? 2 : n, unten - oben + 3, farbe);
            } else {
                rechteck(ebene, &r, x, (spalten[k][x] == EH_NUR_HIGH ? oben : unten) - 1, n, 3, farbe);
            }
            x += n;
        }
    }
}

static void tab_bild(void)
{
    ansicht_schalter(0);
    const eh_ansicht_t *a = &hilfe.ansicht[detail];
    for (int k = 0; k < 2; ++k) {
        for (int x = 0; x < BILD_B; ++x) {
            double t = hilfe.trigger_zeit_us + ((double)x / TEIL_B - a->trigger_teil) * a->zeit_je_teil_us;
            spalten[k][x] = (uint8_t)signal_spalte(&aufgabe.signal, (uint8_t)k, t, t + a->zeit_je_teil_us / TEIL_B);
        }
        /* Flanke genau zwischen zwei Spalten: senkrechten Strich ergänzen */
        for (int x = BILD_B - 1; x > 0; --x) {
            if ((spalten[k][x] | spalten[k][x - 1]) == EH_BEIDES && spalten[k][x] != EH_BEIDES &&
                spalten[k][x - 1] != EH_BEIDES) spalten[k][x] = EH_BEIDES;
        }
    }
    lv_obj_t *b = kasten(inhalt, 30, 50, BILD_B, BILD_H, 0x05080F, 0);
    lv_obj_add_event_cb(b, bild_malen, LV_EVENT_DRAW_MAIN, NULL);
    schrift_bei(inhalt, 10, 50 + volt_y(0, 0) - 10, KLEIN, F_CH1, "1");
    if (aufgabe.lesson->required_channels == 2) schrift_bei(inhalt, 10, 50 + volt_y(1, 0) - 10, KLEIN, F_CH2, "2");
    char u[24], t[64];
    eh_zeit_text(a->zeit_je_teil_us, u, sizeof(u));
    snprintf(t, sizeof(t), "%s je Teil", u);
    schrift_bei(inhalt, 30, 50 + BILD_H + 7, KLEIN, F_TEXT, t);
    schrift_bei(inhalt, 180, 50 + BILD_H + 7, KLEIN, F_GRAU, "1 V je Teil");
    snprintf(t, sizeof(t), "Trigger CH%d", hilfe.trigger_kanal + 1);
    lv_obj_t *l = schrift(inhalt, KLEIN, F_TRIGGER, t);
    lv_obj_align(l, LV_ALIGN_TOP_RIGHT, -10, 50 + BILD_H + 7);
}

/* ---------- Eingabe ---------- */

static int eingabe_nr;
static char eingabe_text[12];
static lv_obj_t *eingabe_feld, *einheit_knopf;
static bool andere_einheit;

typedef struct { const char *von, *nach; double faktor; } umrechnung_t;
static const umrechnung_t umrechnungen[] = {
    { "µs", "ms", 1000 }, { "ms", "µs", 0.001 }, { "Hz", "kHz", 1000 },
};

static const umrechnung_t *umrechnung(const char *einheit)
{
    for (size_t i = 0; i < sizeof(umrechnungen) / sizeof(umrechnungen[0]); ++i) {
        if (!strcmp(einheit, umrechnungen[i].von)) return &umrechnungen[i];
    }
    return NULL;
}

static const char *einheit_jetzt(void)
{
    const char *e = aufgabe.measurements[eingabe_nr].unit;
    return andere_einheit ? umrechnung(e)->nach : e;
}

static bool ist_hex(const scope_measurement_t *m)
{
    return m->value_kind == SCOPE_MEASUREMENT_TEXT && !strncmp(m->value, "0x", 2);
}

static void eingabe_zu(void *unbenutzt)
{
    (void)unbenutzt;
    if (eingabe_fenster) lv_obj_delete(eingabe_fenster);
    eingabe_fenster = NULL;
    zeige_tab(NULL);
}

static void geloest_pruefen(void)
{
    for (int i = 0; i < aufgabe.measurement_count; ++i) if (antwort[i] != RICHTIG) return;
    fortschritt_merken(aufgabe.lesson->id, aufgabe.difficulty);
}

static void auswerten(const char *t)
{
    const scope_measurement_t *m = &aufgabe.measurements[eingabe_nr];
    antwort_t a;
    if (m->value_kind == SCOPE_MEASUREMENT_TEXT) {
        if (ist_hex(m)) {
            a = strtoul(t, NULL, 16) == strtoul(m->value, NULL, 16) ? RICHTIG : FALSCH;
            snprintf(eingegeben[eingabe_nr], sizeof(eingegeben[0]), "0x%02lX", strtoul(t, NULL, 16));
        } else {
            a = !strcmp(t, m->value) ? RICHTIG : FALSCH;
            snprintf(eingegeben[eingabe_nr], sizeof(eingegeben[0]), "%s", t);
        }
    } else {
        char zahl[12];
        snprintf(zahl, sizeof(zahl), "%s", t);
        char *komma = strchr(zahl, ',');
        if (komma) *komma = '.';
        double w = strtod(zahl, NULL);
        if (andere_einheit) w *= umrechnung(m->unit)->faktor;
        double diff = w - m->expected_value;
        a = fabs(diff) <= m->tolerance + 1e-9 ? RICHTIG : diff > 0 ? ZU_HOCH : ZU_NIEDRIG;
        snprintf(eingegeben[eingabe_nr], sizeof(eingegeben[0]), "%s %s", t, einheit_jetzt());
    }
    antwort[eingabe_nr] = a;
    geloest_pruefen();
    lv_async_call(eingabe_zu, NULL);
}

static void feld_neu(void)
{
    const scope_measurement_t *m = &aufgabe.measurements[eingabe_nr];
    if (ist_hex(m)) lv_label_set_text_fmt(eingabe_feld, "0x%s", eingabe_text);
    else lv_label_set_text(eingabe_feld, eingabe_text[0] ? eingabe_text : "0");
}

static void bei_taste(lv_event_t *e)
{
    lv_obj_t *m = lv_event_get_target_obj(e);
    uint32_t nr = lv_buttonmatrix_get_selected_button(m);
    if (nr == LV_BUTTONMATRIX_BUTTON_NONE) return;
    const char *t = lv_buttonmatrix_get_button_text(m, nr);
    size_t n = strlen(eingabe_text);
    if (!strcmp(t, "Abbruch")) { lv_async_call(eingabe_zu, NULL); return; }
    if (!strcmp(t, "OK")) { if (n) auswerten(eingabe_text); return; }
    size_t max = ist_hex(&aufgabe.measurements[eingabe_nr]) ? 2 : 9;
    if (!strcmp(t, S_LOESCHEN)) { if (n) eingabe_text[n - 1] = 0; }
    else if (!strcmp(t, ",")) { if (n && n < max && !strchr(eingabe_text, ',')) strcat(eingabe_text, ","); }
    else if (n < max) strcat(eingabe_text, t);
    feld_neu();
}

static void bei_einheit(lv_event_t *e)
{
    (void)e;
    andere_einheit = !andere_einheit;
    lv_label_set_text(lv_obj_get_child(einheit_knopf, 0), einheit_jetzt());
}

static void bei_auswahl(lv_event_t *e) { auswerten((const char *)lv_event_get_user_data(e)); }
static void bei_abbruch(lv_event_t *e) { (void)e; lv_async_call(eingabe_zu, NULL); }

static void bei_antwort(lv_event_t *e)
{
    static const char *const zahlen[] = { "7", "8", "9", S_LOESCHEN, "\n", "4", "5", "6", ",", "\n",
                                          "1", "2", "3", "0", "\n", "Abbruch", "OK", "" };
    static const char *const hex[] = { "C", "D", "E", "F", "\n", "8", "9", "A", "B", "\n", "4", "5", "6", "7", "\n",
                                       "0", "1", "2", "3", "\n", "Abbruch", S_LOESCHEN, "OK", "" };
    eingabe_nr = (int)wert_von(e);
    if (antwort[eingabe_nr] == RICHTIG || antwort[eingabe_nr] == GEZEIGT) return;
    const scope_measurement_t *m = &aufgabe.measurements[eingabe_nr];
    eingabe_text[0] = 0;
    andere_einheit = false;
    lv_obj_t *f = eingabe_fenster = kasten(wurzel, 0, 0, LCD_BREITE, LCD_HOEHE, F_GRUND, 0);
    lv_obj_set_clickable(f, true); /* nichts darunter anklickbar */
    schrift_bei(f, 16, 14, NORMAL, F_TEXT, m->label);
    if (m->value_kind == SCOPE_MEASUREMENT_TEXT && !ist_hex(m)) {
        const char *a = "HIGH", *b = "LOW";
        if (aufgabe.lesson->id == SCOPE_LESSON_QUADRATURE) { a = "A führt B"; b = "B führt A"; }
        if (aufgabe.lesson->id == SCOPE_LESSON_I2C) { a = "1 (Read)"; b = "0 (Write)"; }
        knopf(f, 12, 100, 222, 110, F_KNOPF, a, bei_auswahl, (intptr_t)a);
        knopf(f, 246, 100, 222, 110, F_KNOPF, b, bei_auswahl, (intptr_t)b);
        knopf(f, 12, 400, 456, 64, F_KNOPF, "Abbruch", bei_abbruch, 0);
        return;
    }
    lv_obj_t *k = kasten(f, 12, 52, 330, 60, F_KARTE, 10);
    eingabe_feld = schrift(k, GROSS, F_TEXT, "");
    lv_obj_align(eingabe_feld, LV_ALIGN_RIGHT_MID, -16, 0);
    if (umrechnung(m->unit)) {
        einheit_knopf = knopf(f, 354, 52, 114, 60, F_AKZENT, m->unit, bei_einheit, 0);
    } else {
        schrift_bei(f, 362, 70, NORMAL, F_GRAU, m->unit);
    }
    feld_neu();
    tastenfeld(f, ist_hex(m) ? hex : zahlen, GROSS, 118, 356, bei_taste);
}

/* ---------- Reiter Prüfen ---------- */

static void bei_loesung(lv_event_t *e)
{
    (void)e;
    for (int i = 0; i < aufgabe.measurement_count; ++i) if (antwort[i] != RICHTIG) antwort[i] = GEZEIGT;
    lv_async_call(zeige_tab, NULL);
}

static void tab_pruefen(void)
{
    int richtig = 0, fertig = 0;
    for (int i = 0; i < aufgabe.measurement_count; ++i) {
        const scope_measurement_t *m = &aufgabe.measurements[i];
        lv_obj_t *k = kasten(inhalt, 12, i * 96, 456, 88, F_KARTE, 10);
        lv_obj_set_clickable(k, true);
        lv_obj_set_style_bg_color(k, lv_color_hex(F_KNOPF), LV_STATE_PRESSED);
        lv_obj_add_event_cb(k, bei_antwort, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        schrift_bei(k, 14, 8, KLEIN, F_GRAU, m->label);
        const char *wert = eingegeben[i], *hinweis = "", *zeichen = "";
        uint32_t farbe = F_TEXT;
        char loesung[40], punkt_komma[32];
        snprintf(punkt_komma, sizeof(punkt_komma), "%s", m->value);
        if (m->value_kind == SCOPE_MEASUREMENT_NUMERIC) {
            char *p = strchr(punkt_komma, '.');
            if (p) *p = ',';
        }
        switch (antwort[i]) {
        case OFFEN: wert = "Antippen und Messwert eingeben"; break;
        case RICHTIG:
            farbe = F_GUT; zeichen = S_HAKEN; ++richtig; ++fertig;
            snprintf(loesung, sizeof(loesung), "Genau: %s", punkt_komma);
            hinweis = loesung;
            break;
        case ZU_HOCH: farbe = F_SCHLECHT; zeichen = S_KREUZ; hinweis = "Zu hoch, versuch es noch einmal"; break;
        case ZU_NIEDRIG: farbe = F_SCHLECHT; zeichen = S_KREUZ; hinweis = "Zu niedrig, versuch es noch einmal"; break;
        case FALSCH: farbe = F_SCHLECHT; zeichen = S_KREUZ; hinweis = "Stimmt nicht, versuch es noch einmal"; break;
        case GEZEIGT: wert = punkt_komma; farbe = F_TRIGGER; hinweis = m->calculation; ++fertig; break;
        }
        schrift_bei(k, 14, 31, NORMAL, farbe, wert);
        lv_obj_t *h = schrift_bei(k, 14, 60, KLEIN, F_GRAU, hinweis);
        lv_obj_set_width(h, 400);
        lv_label_set_long_mode(h, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_align(schrift(k, GROSS, farbe, zeichen), LV_ALIGN_RIGHT_MID, -14, 0);
    }
    if (fertig == aufgabe.measurement_count) {
        knopf(inhalt, 12, 292, 456, 54, richtig == fertig ? 0x1E8E55 : F_AKZENT,
              richtig == fertig ? "Alles richtig! Neues Signal" : "Neues Signal", bei_neu, 0);
    } else {
        knopf(inhalt, 12, 292, 456, 54, F_KNOPF, "Lösung zeigen", bei_loesung, 0);
    }
}

/* ---------- Aufgabenseite ---------- */

static void bei_tab(lv_event_t *e)
{
    tab = (tab_t)wert_von(e);
    lv_async_call(zeige_aufgabe, NULL);
}

static void zeige_tab(void *unbenutzt)
{
    (void)unbenutzt;
    if (!inhalt) return;
    lv_obj_clean(inhalt);
    switch (tab) {
    case TAB_AUFGABE: tab_aufgabe(); break;
    case TAB_EINSTELLEN: tab_einstellen(); break;
    case TAB_BILD: tab_bild(); break;
    default: tab_pruefen(); break;
    }
}

static void zeige_aufgabe(void *unbenutzt)
{
    (void)unbenutzt;
    static const char *const namen[TAB_ANZAHL] = { "Aufgabe", "Einstellen", "Bild", "Prüfen" };
    seite_leeren();
    knopf(wurzel, 6, 6, 52, 46, F_KNOPF, S_ZURUECK, bei_zurueck, 0);
    schrift_bei(wurzel, 70, 7, NORMAL, F_TEXT, aufgabe.lesson->title);
    schrift_bei(wurzel, 70, 33, KLEIN, F_GRAU, stufen[aufgabe.difficulty - 1]);
    knopf(wurzel, 422, 6, 52, 46, F_KNOPF, S_NEU, bei_neu, 0);
    inhalt = kasten(wurzel, 0, KOPF_H, LCD_BREITE, INHALT_H, F_GRUND, 0);
    const bool alle = hilfen_an(); /* sonst nur Aufgabe und Prüfen */
    for (int i = 0, x = 4; i < TAB_ANZAHL; ++i) {
        if (!alle && (i == TAB_EINSTELLEN || i == TAB_BILD)) continue;
        knopf(wurzel, x, LCD_HOEHE - TAB_H + 6, alle ? 115 : 234, TAB_H - 10, tab == i ? F_AKZENT : F_KNOPF, namen[i], bei_tab, i);
        x += alle ? 119 : 238;
    }
    zeige_tab(NULL);
}

static void bei_meldung_zu(lv_event_t *e) { lv_obj_delete_async(lv_event_get_target_obj(e)); }

void ui_meldung(const char *t)
{
    lv_obj_t *o = kasten(lv_layer_top(), 30, 150, 420, 180, 0x5A1F2B, 14);
    lv_obj_set_clickable(o, true);
    lv_obj_add_event_cb(o, bei_meldung_zu, LV_EVENT_CLICKED, NULL);
    lv_obj_t *l = schrift(o, NORMAL, F_TEXT, t);
    lv_obj_set_width(l, 380);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(l);
}

void ui_start(const ui_dienste_t *d)
{
    dienste = d;
    wurzel = lv_screen_active();
    lv_obj_set_style_bg_color(wurzel, lv_color_hex(F_GRUND), 0);
    lv_obj_set_scrollable(wurzel, false);
    einstellungen_start();
    zeige_liste(NULL);
}
