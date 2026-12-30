#pragma once
/* Bausteine, die ui.c und ui_einstellungen.c gemeinsam nutzen. Nicht für andere Dateien. */
#include <stdint.h>
#include "lvgl.h"
#include "pins.h"
#include "ui.h"

LV_FONT_DECLARE(schrift_16)
LV_FONT_DECLARE(schrift_20)
LV_FONT_DECLARE(schrift_28)
#define KLEIN &schrift_16
#define NORMAL &schrift_20
#define GROSS &schrift_28

#define F_GRUND 0x0B1220
#define F_KARTE 0x18233A
#define F_KNOPF 0x2A3A5C
#define F_AKZENT 0x2F7DE1
#define F_TEXT 0xF1F5FB
#define F_GRAU 0xA9B8CF
/* Kanalfarben wie am Hantek DSO2D15. Nichts anderes unter Einstellen und Bild so färben. */
#define F_CH1 0xFFD23F
#define F_CH2 0x6BE83C
#define F_GUT 0x3DDC84
#define F_SCHLECHT 0xFF7B7B
#define F_TRIGGER 0xFF9F43
#define F_WARNUNG 0x9B2F3F

#define S_ZURUECK "\xEF\x81\x93"
#define S_NEU "\xEF\x80\xA1"
#define S_HAKEN "\xEF\x80\x8C"
#define S_KREUZ "\xEF\x80\x8D"
#define S_LOESCHEN "\xEF\x95\x9A"
#define S_WEITER "\xEF\x81\x94"
#define S_ZAHNRAD "\xEF\x80\x93"

#define KOPF_H 60

extern const ui_dienste_t *dienste;
extern lv_obj_t *wurzel;

lv_obj_t *kasten(lv_obj_t *in, int x, int y, int b, int h, uint32_t farbe, int radius);
lv_obj_t *schrift(lv_obj_t *in, const lv_font_t *art, uint32_t farbe, const char *text);
lv_obj_t *schrift_bei(lv_obj_t *in, int x, int y, const lv_font_t *art, uint32_t farbe, const char *text);
lv_obj_t *knopf(lv_obj_t *in, int x, int y, int b, int h, uint32_t farbe, const char *text,
                lv_event_cb_t bei_klick, intptr_t wert);
lv_obj_t *tastenfeld(lv_obj_t *in, const char *const *tasten, const lv_font_t *art, int y, int h, lv_event_cb_t bei_taste);
intptr_t wert_von(lv_event_t *e);
void seite_leeren(void);

/* Seiten. Aus Ereignissen nur über lv_async_call aufrufen. */
void zeige_liste(void *unbenutzt);
void zeige_einstellungen(void *unbenutzt);

/* Helligkeit einstellen und Abdunkeln nach Ruhezeit starten */
void einstellungen_start(void);
