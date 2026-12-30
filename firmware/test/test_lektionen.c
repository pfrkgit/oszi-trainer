/* Prüft alle Lektionen am PC: Die Messwerte werden aus dem erzeugten Signal
 * unabhängig nachgemessen und mit der hinterlegten Lösung verglichen. Dazu:
 * passt es in den RMT-Speicher, rastet der Trigger ein, ist alles im Bild. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "einstellhilfe.h"
#include "rmt_folge.h"

static uint32_t zufall = 12345;
uint32_t esp_random(void)
{
    zufall ^= zufall << 13; zufall ^= zufall >> 17; zufall ^= zufall << 5;
    return zufall;
}

static int fehler;
static const scope_lesson_instance_t *A;
#define PRUEFE(b, ...) do { if (!(b)) { if (fehler++ < 40) { \
    printf("FEHLER %s Stufe %d: ", A->lesson->title, A->difficulty); printf(__VA_ARGS__); printf("\n"); } } } while (0)

static bool pegel(int k, double t) { return signal_pegel(&A->signal, (uint8_t)k, t + 1e-4); }
/* nächste Flanke der Richtung auf Kanal k nach t */
static double fl(int k, double t, bool auf)
{
    double f; bool r;
    while (signal_naechste_flanke(&A->signal, (uint8_t)k, t, &f, &r)) { if (r == auf) return f; t = f; }
    return NAN;
}
static void wert(int i, double gemessen)
{
    const scope_measurement_t *m = &A->measurements[i];
    PRUEFE(m->value_kind == SCOPE_MEASUREMENT_NUMERIC, "%s ist kein Zahlenwert", m->label);
    PRUEFE(fabs(gemessen - m->expected_value) <= m->tolerance + 0.0051 * fabs(m->expected_value) + 1e-9,
           "%s: Lösung %g, gemessen %g", m->label, m->expected_value, gemessen);
}
static void text(int i, const char *gemessen)
{
    PRUEFE(!strcmp(A->measurements[i].value, gemessen), "%s: Lösung %s, gemessen %s",
           A->measurements[i].label, A->measurements[i].value, gemessen);
}
static void byte_text(int i, unsigned b) { char s[8]; snprintf(s, sizeof s, "0x%02X", b); text(i, s); }

static int pulse(int k, double von, double bis)
{
    int n = 0;
    for (double t = fl(k, von - 0.01, true); t < bis; t = fl(k, t, true)) ++n;
    return n;
}

static void nachmessen(const einstellhilfe_t *h)
{
    const double t0 = h->trigger_zeit_us, L = signal_dauer_us(&A->signal);
    double auf = fl(0, -1e-3, true), ab = fl(0, auf, false), auf2 = fl(0, auf, true);
    switch (A->lesson->id) {
    case SCOPE_LESSON_PERIODIC: wert(0, 1e6 / (auf2 - auf)); wert(1, auf2 - auf); wert(2, 100 * (ab - auf) / (auf2 - auf)); break;
    case SCOPE_LESSON_PULSE_WIDTH: wert(0, ab - auf); wert(1, auf2 - ab); wert(2, 100 * (ab - auf) / (auf2 - auf)); break;
    case SCOPE_LESSON_TACHOMETER: wert(0, 1e6 / (auf2 - auf)); wert(1, auf2 - auf);
        wert(2, 60e6 / (auf2 - auf) / A->parameters.tachometer.pulses_per_revolution); break;
    case SCOPE_LESSON_BURST: {
        int n = pulse(0, t0, t0 + L);
        double letzte = t0; for (int i = 1; i < n; ++i) letzte = fl(0, letzte, true);
        double ende = fl(0, letzte, false);
        wert(0, n); wert(1, (ende - t0) / 1000); wert(2, (fl(0, ende, true) - ende) / 1000); break; }
    case SCOPE_LESSON_MISSING_PULSE: {
        double lang = 0, kurz = 1e12, t = t0;
        for (int i = 0; i < 40; ++i) { double n = fl(0, t, true); if (n - t > lang) lang = n - t; if (n - t < kurz) kurz = n - t; t = n; }
        wert(0, kurz); wert(1, lang); wert(2, pulse(0, t0, t0 + L)); break; }
    case SCOPE_LESSON_SERVO: wert(0, auf2 - auf); wert(1, ab - auf); wert(2, (ab - auf - 1000) * 0.18); break;
    case SCOPE_LESSON_BUTTON_BOUNCE: {
        double t = t0, letzte = t0; int n = 1; bool r;
        for (;;) { double f; signal_naechste_flanke(&A->signal, 0, t, &f, &r); if (f - t > 5000) break; letzte = t = f; ++n; }
        wert(0, n); wert(1, (letzte - t0) / 1000); text(2, pegel(0, letzte + 5000) ? "HIGH" : "LOW"); break; }
    case SCOPE_LESSON_UART: {
        double bit = 1e12, t = t0; bool r;
        for (int i = 0; i < 40; ++i) { double f; signal_naechste_flanke(&A->signal, 0, t, &f, &r); if (f - t < bit) bit = f - t; t = f; }
        double soll = A->measurements[0].expected_value; bit /= floor(bit / soll + 0.5);
        unsigned b = 0; for (int i = 0; i < 8; ++i) b |= (unsigned)pegel(0, t0 + (1.5 + i) * bit) << i;
        PRUEFE(!pegel(0, t0 + bit / 2) && pegel(0, t0 + 9.5 * bit), "Start- oder Stoppbit falsch");
        wert(0, bit); wert(1, 1e6 / bit); byte_text(2, b); break; }
    case SCOPE_LESSON_ALTERNATING: {
        double d = L / 2, a = fl(0, -1e-3, true), b = fl(0, d + 10, true);
        wert(0, 1e6 / (fl(0, a, true) - a)); wert(1, 1e6 / (fl(0, b, true) - b)); wert(2, d / 1000); break; }
    case SCOPE_LESSON_TRIGGER_RESPONSE: { double c = fl(1, t0, true);
        wert(0, fl(0, t0, false) - t0); wert(1, fl(1, c, false) - c); wert(2, c - t0); break; }
    case SCOPE_LESSON_PHASE_SHIFT: { double c = fl(1, t0, true);
        wert(0, fl(0, t0, true) - t0); wert(1, c - t0); wert(2, 360 * (c - t0) / (fl(0, t0, true) - t0)); break; }
    case SCOPE_LESSON_FREQUENCY_DIVIDER: { double e = auf2 - auf, c = fl(1, t0, true) - t0;
        wert(0, 1e6 / e); wert(1, 1e6 / c); wert(2, c / e); break; }
    case SCOPE_LESSON_ULTRASONIC: { double c = fl(1, t0, true), w = fl(1, c, false) - c;
        wert(0, c - t0); wert(1, w); wert(2, w / 58); break; }
    case SCOPE_LESSON_GATED_PWM: { double ende = fl(0, t0, false);
        wert(0, fl(1, t0, true) - t0); wert(1, pulse(1, t0, ende)); wert(2, (ende - t0) / 1000); break; }
    case SCOPE_LESSON_QUADRATURE: { bool b_schon = pegel(1, t0); double T = fl(0, t0, true) - t0, c = fl(1, t0 - T / 2, true);
        wert(0, T); wert(1, fabs(c - t0)); text(2, b_schon ? "B führt A" : "A führt B"); break; }
    case SCOPE_LESSON_GLITCH: { double t = fl(0, t0, true), e = fl(0, t, true);
        wert(0, fl(0, e, true) - e); wert(1, fl(0, t0, false) - t0); wert(2, L / 1000); break; }
    case SCOPE_LESSON_MANCHESTER: { /* IEEE 802.3: 1 = steigend in der Bitmitte */
        double bit = A->parameters.manchester.bit_us, anfang = 4 * bit; unsigned b = 0;
        for (int i = 0; i < 8; ++i) { bool v = pegel(0, anfang + (i + .25) * bit), n = pegel(0, anfang + (i + .75) * bit);
            PRUEFE(v != n, "keine Flanke in Bitmitte %d", i); b = b << 1 | (unsigned)n; }
        double kuerzeste = 1e12, t = t0, f; bool r;
        for (int i = 0; i < 30; ++i) { signal_naechste_flanke(&A->signal, 0, t, &f, &r); if (f - t < kuerzeste) kuerzeste = f - t; t = f; }
        wert(0, 2 * kuerzeste); wert(1, 1e6 / (2 * kuerzeste)); byte_text(2, b); break; }
    case SCOPE_LESSON_NEOPIXEL: { double t = t0, kurz = 1e9, lang = 0; double br[8]; unsigned b = 0;
        for (int i = 0; i < 8; ++i) { br[i] = fl(0, t, false) - t; if (br[i] < kurz) kurz = br[i]; if (br[i] > lang) lang = br[i]; t = fl(0, t, true); }
        for (int i = 0; i < 8; ++i) b = b << 1 | (br[i] > (kurz + lang) / 2);
        wert(0, kurz); wert(1, lang); byte_text(2, b); break; }
    case SCOPE_LESSON_PWM_DAC: { double T = fl(0, t0, true) - t0, dmin = 1, dmax = 0, t = t0; int schmal = 0;
        for (int i = 0; i < 40; ++i) { double d = (fl(0, t, false) - t) / T; if (d < dmin) dmin = d; if (d > dmax) dmax = d; t = fl(0, t, true); }
        for (t = t0; fabs((fl(0, t, false) - t) / T - dmin) < .01; t = fl(0, t, true)) ++schmal;
        wert(0, T); wert(1, schmal * T); wert(2, 100 * (dmax - dmin)); break; }
    case SCOPE_LESSON_SPI: { unsigned b = 0; double t = t0;
        for (int i = 0; i < 8; ++i) { b = b << 1 | (unsigned)pegel(1, t); PRUEFE(pegel(1, t - 1) == pegel(1, t), "MOSI wechselt an der Abtastflanke"); t = fl(0, t, true); }
        double T = fl(0, t0, true) - t0; const eh_ansicht_t *d = &h->ansicht[1];
        double links = t0 - d->trigger_teil * d->zeit_je_teil_us, f; bool r;
        signal_naechste_flanke(&A->signal, 1, links, &f, &r);
        double takt_auf = fl(0, f + 1e-3, true);
        PRUEFE(takt_auf <= links + 10 * d->zeit_je_teil_us, "Setup-Zeit nicht im Detailbild");
        wert(0, 1e6 / T); wert(1, takt_auf - f); byte_text(2, b); break; }
    case SCOPE_LESSON_STEPPER: { double s = fl(0, t0, true);
        wert(0, 1e6 / (fl(0, s, true) - s)); wert(1, pulse(0, t0, t0 + L - 1)); wert(2, s - t0); break; }
    case SCOPE_LESSON_I2C: { unsigned b = 0; double t = t0;
        PRUEFE(pegel(0, t0), "START nicht bei SCL HIGH");
        for (int i = 0; i < 9; ++i) { t = fl(0, t, true); double e = fl(0, t, false);
            double f; bool r; signal_naechste_flanke(&A->signal, 1, t, &f, &r);
            PRUEFE(f >= e - 1e-6, "SDA wechselt bei SCL HIGH, Takt %d", i);
            if (i < 8) b = b << 1 | (unsigned)pegel(1, t); else PRUEFE(!pegel(1, t), "kein ACK"); }
        double s = fl(0, t0, true); wert(0, 1e6 / (fl(0, s, true) - s)); byte_text(1, b >> 1);
        text(2, b & 1 ? "1 (Read)" : "0 (Write)"); break; }
    case SCOPE_LESSON_DEADTIME: wert(0, 1e6 / (auf2 - auf)); wert(1, ab - auf); wert(2, fl(1, ab, true) - ab);
        for (double t = 0; t < L; t += .5) PRUEFE(!(pegel(0, t) && pegel(1, t)), "beide Schalter gleichzeitig an"); break;
    default: PRUEFE(0, "Lektion ohne Prüfung");
    }
}

/* Oszilloskop nachspielen: erste passende Flanke nach Ablauf des Holdoffs löst aus */
static void trigger_pruefen(const einstellhilfe_t *h)
{
    const double L = signal_dauer_us(&A->signal);
    if (h->modus == EH_EINZEL) return;
    for (int start = 0; start < 7; ++start) {
        double t = L * start / 7.0;
        for (int i = 0; i < 60; ++i) {
            double f = t;
            do { f = fl(h->trigger_kanal, f, h->steigend); }
            while (h->puls_kuerzer_us > 0 && fl(h->trigger_kanal, f, false) - f >= h->puls_kuerzer_us);
            if (i > 50) {
                double lage = fmod(f - h->trigger_zeit_us + 0.01 + L, L);
                PRUEFE(lage < 0.02, "Trigger rastet nicht ein, Versatz %g µs, Holdoff %g", lage, h->holdoff_us);
            }
            t = f + (h->holdoff_us > 0 ? h->holdoff_us : 1e-3);
        }
    }
}

int main(void)
{
    size_t groesster = 0, laengster_text = 0, laeufe = 0;
    for (int id = 0; id < SCOPEBUDDY_LESSON_COUNT; ++id) {
        for (int stufe = 1; stufe <= 3; ++stufe) {
            for (int i = 0; i < 300; ++i, ++laeufe) {
                static scope_lesson_instance_t a; static einstellhilfe_t h;
                esp_err_t e = scopebuddy_generate_lesson((scope_lesson_id_t)id, (uint8_t)stufe, &a);
                A = &a;
                PRUEFE(e == ESP_OK, "Erzeugen: %x", e);
                if (e != ESP_OK) continue;
                if (strlen(a.context) > laengster_text) laengster_text = strlen(a.context);
                PRUEFE(strlen(a.context) < sizeof(a.context) - 1, "Aufgabentext abgeschnitten");
                einstellhilfe_berechnen(&a, &h);
                rmt_zeichen_t z[RMT_MAX_ZEICHEN];
                const scope_timeline_spec_t *f[2] = { 0 };
                if (a.signal.kind == SCOPE_SIGNAL_SEQUENCE) f[0] = &a.signal.data.sequence.timeline;
                if (a.signal.kind == SCOPE_SIGNAL_SEQUENCE_PAIR) { f[0] = &a.signal.data.pair.channels[0]; f[1] = &a.signal.data.pair.channels[1]; }
                double summe[2] = { 0 };
                for (int k = 0; k < 2; ++k) if (f[k]) {
                    size_t n = rmt_folge(f[k], z);
                    PRUEFE(n > 0, "CH%d passt nicht in den RMT-Speicher", k + 1);
                    if (n > groesster) groesster = n;
                    for (size_t j = 0; j < n; ++j) { PRUEFE(z[j].dauer0 && z[j].dauer1, "RMT-Dauer 0"); summe[k] += z[j].dauer0 + z[j].dauer1; }
                    PRUEFE(fabs(summe[k] - signal_dauer_us(&a.signal)) < .5, "CH%d Dauer falsch", k + 1);
                }
                if (a.signal.kind != SCOPE_SIGNAL_ALTERNATING) {
                    bool auf = h.steigend;
                    PRUEFE(signal_pegel(&a.signal, h.trigger_kanal, h.trigger_zeit_us) == auf &&
                           signal_pegel(&a.signal, h.trigger_kanal, h.trigger_zeit_us - .01) != auf, "keine Triggerflanke");
                    trigger_pruefen(&h);
                }
                for (int v = 0; v < 2; ++v)
                    PRUEFE(h.ansicht[v].zeit_je_teil_us >= .5 && h.ansicht[v].trigger_teil >= 1 && h.ansicht[v].trigger_teil <= 9 &&
                           h.ansicht[v].zweck[0], "Ansicht %d unbrauchbar", v);
                PRUEFE(h.ansicht[1].zeit_je_teil_us <= h.ansicht[0].zeit_je_teil_us, "Detail gröber als Überblick");
                nachmessen(&h);
                if (i == 0) {
                    char u[24], d[24], o[24]; eh_zeit_text(h.ansicht[0].zeit_je_teil_us, u, 24);
                    eh_zeit_text(h.ansicht[1].zeit_je_teil_us, d, 24); eh_zeit_text(h.holdoff_us, o, 24);
                    printf("%-24s %d  Überblick %-8s Detail %-8s Holdoff %s\n", a.lesson->title, stufe, u, d, h.holdoff_us > 0 ? o : "-");
                }
            }
        }
    }
    printf("\n%zu Läufe, %d Fehler, höchstens %zu von %d RMT-Zeichen, längster Text %zu Byte\n",
           laeufe, fehler, groesster, RMT_MAX_ZEICHEN, laengster_text);
    return fehler ? 1 : 0;
}
