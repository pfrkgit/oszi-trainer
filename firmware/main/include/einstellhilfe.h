#pragma once
/* Berechnet aus dem Signal, was am Oszilloskop einzustellen ist, und liefert
 * das Schirmbild dazu. Reine Rechnung ohne Hardware, am PC testbar. */
#include <stdbool.h>
#include <stddef.h>
#include "scopebuddy_lessons.h"

#define EH_TEILE_X 10
#define EH_TEILE_Y 8
#define EH_VOLT_JE_TEIL 1.0
#define EH_PEGEL_V 1.65
#define EH_HIGH_V 3.3

typedef enum { EH_AUTO, EH_NORMAL, EH_EINZEL } eh_modus_t;

typedef struct {
    double zeit_je_teil_us;
    double trigger_teil;     /* Lage des Triggerpunkts, Teile vom linken Rand */
    const char *zweck;       /* was man in dieser Ansicht misst */
} eh_ansicht_t;

typedef struct {
    eh_ansicht_t ansicht[2]; /* 0 = Überblick, 1 = Detail */
    uint8_t trigger_kanal;   /* 0 = CH1, 1 = CH2 */
    bool steigend;
    eh_modus_t modus;
    double puls_kuerzer_us;  /* > 0: Pulsbreiten-Trigger auf kürzere HIGH-Pulse */
    double holdoff_us;       /* 0 = nicht nötig */
    double trigger_zeit_us;  /* Zeitpunkt der Triggerflanke im Signal */
    double nullpunkt[2];     /* Nulllinie, Teile über der Bildmitte */
} einstellhilfe_t;

typedef enum { EH_NUR_LOW = 1, EH_NUR_HIGH = 2, EH_BEIDES = 3 } eh_spalte_t;

void einstellhilfe_berechnen(const scope_lesson_instance_t *aufgabe, einstellhilfe_t *hilfe);

/* Länge einer Wiederholung des Signals */
double signal_dauer_us(const scope_signal_spec_t *signal);
/* Pegel zum Zeitpunkt t, t darf auch negativ oder größer als die Dauer sein */
bool signal_pegel(const scope_signal_spec_t *signal, uint8_t kanal, double t_us);
/* Nächste Flanke nach t. Falsch, wenn der Kanal konstant ist. */
bool signal_naechste_flanke(const scope_signal_spec_t *signal, uint8_t kanal, double t_us,
                            double *flanke_us, bool *steigend);
/* Welche Pegel zwischen t0 und t1 vorkommen */
eh_spalte_t signal_spalte(const scope_signal_spec_t *signal, uint8_t kanal, double t0, double t1);

/* "200 µs", "2,5 ms" */
void eh_zeit_text(double us, char *aus, size_t groesse);
/* Zahl mit Komma, ohne unnötige Nullen */
void eh_zahl_text(double wert, int stellen, char *aus, size_t groesse);
