#include "einstellhilfe.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define WINZIG 1e-6

/* ---------- Signal lesen ---------- */

static double periode_us(const scope_pwm_spec_t *p) { return 1e6 / p->frequency_hz; }
static double high_us(const scope_pwm_spec_t *p) { return periode_us(p) * p->duty_percent / 100.0; }

static double folge_dauer(const scope_timeline_spec_t *f)
{
    double summe = 0;
    for (size_t i = 0; i < f->segment_count; ++i) summe += f->segments[i].duration_us;
    return summe;
}

static const scope_timeline_spec_t *folge(const scope_signal_spec_t *s, uint8_t kanal)
{
    if (s->kind == SCOPE_SIGNAL_SEQUENCE && kanal == 0) return &s->data.sequence.timeline;
    if (s->kind == SCOPE_SIGNAL_SEQUENCE_PAIR && kanal < 2) return &s->data.pair.channels[kanal];
    return NULL;
}

double signal_dauer_us(const scope_signal_spec_t *s)
{
    if (s->kind == SCOPE_SIGNAL_PWM) return periode_us(&s->data.pwm);
    if (s->kind == SCOPE_SIGNAL_ALTERNATING) return 2000.0 * s->data.alternating.state_duration_ms;
    return folge_dauer(folge(s, 0));
}

/* Zeit seit Beginn der laufenden Wiederholung */
static double umlauf(double t, double dauer)
{
    double r = fmod(t, dauer);
    if (r < 0) r += dauer;
    return r >= dauer - WINZIG ? 0 : r;
}

static bool pwm_pegel(const scope_pwm_spec_t *p, double t)
{
    return umlauf(t, periode_us(p)) < high_us(p) - WINZIG;
}

static double pwm_naechste(const scope_pwm_spec_t *p, double t)
{
    double r = umlauf(t, periode_us(p));
    return t + (r < high_us(p) - WINZIG ? high_us(p) - r : periode_us(p) - r);
}

bool signal_pegel(const scope_signal_spec_t *s, uint8_t kanal, double t)
{
    if (s->kind == SCOPE_SIGNAL_PWM) return kanal == 0 && pwm_pegel(&s->data.pwm, t);
    if (s->kind == SCOPE_SIGNAL_ALTERNATING) {
        if (kanal != 0) return false;
        double halb = 1000.0 * s->data.alternating.state_duration_ms;
        double r = umlauf(t, 2 * halb);
        return r < halb ? pwm_pegel(&s->data.alternating.state_a, r)
                        : pwm_pegel(&s->data.alternating.state_b, r - halb);
    }
    const scope_timeline_spec_t *f = folge(s, kanal);
    if (!f || f->segment_count == 0) return false;
    double r = umlauf(t, folge_dauer(f)), ende = 0;
    for (size_t i = 0; i < f->segment_count; ++i) {
        ende += f->segments[i].duration_us;
        if (r < ende - WINZIG) return f->segments[i].level;
    }
    return f->segments[0].level;
}

bool signal_naechste_flanke(const scope_signal_spec_t *s, uint8_t kanal, double t,
                            double *flanke, bool *steigend)
{
    bool pegel = signal_pegel(s, kanal, t);
    double kandidat = t;
    const scope_timeline_spec_t *f = folge(s, kanal);
    if (!f && kanal != 0) return false;
    /* Höchstens zwei Umläufe absuchen, dann ist der Kanal konstant */
    size_t versuche = f ? 2 * f->segment_count + 2 : 6;
    while (versuche--) {
        if (f) {
            double dauer = folge_dauer(f), r = umlauf(kandidat, dauer), ende = 0;
            for (size_t i = 0; i < f->segment_count; ++i) {
                ende += f->segments[i].duration_us;
                if (r < ende - WINZIG) break;
            }
            kandidat += ende - r;
        } else if (s->kind == SCOPE_SIGNAL_PWM) {
            kandidat = pwm_naechste(&s->data.pwm, kandidat);
        } else {
            double halb = 1000.0 * s->data.alternating.state_duration_ms;
            double r = umlauf(kandidat, 2 * halb);
            bool b = r >= halb;
            double lokal = b ? r - halb : r;
            double n = pwm_naechste(b ? &s->data.alternating.state_b : &s->data.alternating.state_a, lokal);
            kandidat += (n > halb ? halb : n) - lokal;
        }
        if (signal_pegel(s, kanal, kandidat) != pegel) {
            *flanke = kandidat;
            *steigend = !pegel;
            return true;
        }
    }
    return false;
}

eh_spalte_t signal_spalte(const scope_signal_spec_t *s, uint8_t kanal, double t0, double t1)
{
    double flanke;
    bool steigend;
    if (signal_naechste_flanke(s, kanal, t0, &flanke, &steigend) && flanke < t1) return EH_BEIDES;
    return signal_pegel(s, kanal, t0) ? EH_NUR_HIGH : EH_NUR_LOW;
}

/* ---------- Einstellungen berechnen ---------- */

/* Nächstgrößere Stufe der üblichen Reihe 1-2-5 */
static double stufe_auf(double wert)
{
    double zehner = pow(10.0, floor(log10(wert)));
    static const double stufen[] = { 1, 2, 5, 10 };
    for (size_t i = 0; i < 4; ++i) {
        if (stufen[i] * zehner >= wert * (1 - 1e-9)) return stufen[i] * zehner;
    }
    return 10 * zehner;
}

/* Kleinste Zeitbasis, bei der [Trigger - vor, Trigger + nach] ganz im Bild liegt */
static eh_ansicht_t ansicht(double vor, double nach, const char *zweck)
{
    double tdiv = stufe_auf((vor + nach) * 1.02 / (EH_TEILE_X - 1));
    for (;;) {
        double links = ceil(vor / tdiv + 0.25);
        if (links < 1) links = 1;
        if (links + nach / tdiv <= EH_TEILE_X - 0.1) {
            return (eh_ansicht_t){ .zeit_je_teil_us = tdiv, .trigger_teil = links, .zweck = zweck };
        }
        tdiv = stufe_auf(tdiv * 1.01);
    }
}

/* Sucht die Triggerflanke nach der längsten Pause und den passenden Holdoff.
 * Mit ihm überspringt das Oszilloskop alle weiteren Flanken im selben Paket. */
static void trigger_suchen(const scope_signal_spec_t *s, einstellhilfe_t *h)
{
    double dauer = signal_dauer_us(s), t = -WINZIG * 2, flanke = 0;
    double zeiten[SCOPEBUDDY_MAX_SEGMENTS];
    size_t n = 0;
    bool auf;
    while (n < SCOPEBUDDY_MAX_SEGMENTS && signal_naechste_flanke(s, h->trigger_kanal, t, &flanke, &auf) &&
           flanke < dauer - WINZIG * 4) {
        t = flanke;
        if (auf != h->steigend) continue;
        if (h->puls_kuerzer_us > 0) {
            double ende;
            bool egal;
            if (!signal_naechste_flanke(s, h->trigger_kanal, flanke, &ende, &egal) ||
                ende - flanke >= h->puls_kuerzer_us) continue;
        }
        zeiten[n++] = flanke;
    }
    if (n == 0) return;
    size_t beste = 0;
    double pause = -1;
    for (size_t i = 0; i < n; ++i) {
        double davor = i ? zeiten[i] - zeiten[i - 1] : zeiten[0] + dauer - zeiten[n - 1];
        if (davor > pause + WINZIG) { pause = davor; beste = i; }
    }
    h->trigger_zeit_us = zeiten[beste];
    if (n == 1) return;
    double andere = 0; /* zweitlängste Pause */
    for (size_t i = 0; i < n; ++i) {
        double davor = i ? zeiten[i] - zeiten[i - 1] : zeiten[0] + dauer - zeiten[n - 1];
        if (i != beste && davor > andere) andere = davor;
    }
    /* Mitte des Bereichs, in dem der Trigger sicher einrastet */
    double von = dauer - pause, bis = dauer - andere;
    if (bis <= von + WINZIG) return;
    double mitte = (von + bis) / 2;
    double raster = pow(10.0, floor(log10(mitte)) - 1);
    double rund = floor(mitte / raster + 0.5) * raster;
    if (rund <= von || rund >= bis) {
        raster /= 10;
        rund = floor(mitte / raster + 0.5) * raster;
    }
    h->holdoff_us = rund;
}

void einstellhilfe_berechnen(const scope_lesson_instance_t *a, einstellhilfe_t *h)
{
    memset(h, 0, sizeof(*h));
    h->steigend = true;
    h->modus = EH_NORMAL;
    if (a->lesson->required_channels == 2) {
        h->nullpunkt[0] = 0.5;
        h->nullpunkt[1] = -3.5;
    } else {
        h->nullpunkt[0] = -1.5;
        h->nullpunkt[1] = -1.5;
    }
    switch (a->lesson->id) {
    case SCOPE_LESSON_FREQUENCY_DIVIDER:
    case SCOPE_LESSON_STEPPER: h->trigger_kanal = 1; break;
    case SCOPE_LESSON_I2C: h->trigger_kanal = 1; h->steigend = false; break;
    case SCOPE_LESSON_UART:
    case SCOPE_LESSON_DEADTIME: h->steigend = false; break;
    case SCOPE_LESSON_BUTTON_BOUNCE:
    case SCOPE_LESSON_ALTERNATING: h->modus = EH_EINZEL; break;
    case SCOPE_LESSON_GLITCH: h->puls_kuerzer_us = 20; break;
    case SCOPE_LESSON_PWM_DAC: h->puls_kuerzer_us = 30; break;
    case SCOPE_LESSON_PERIODIC:
    case SCOPE_LESSON_PULSE_WIDTH:
    case SCOPE_LESSON_TACHOMETER: h->modus = EH_AUTO; break;
    default: break;
    }
    if (a->signal.kind != SCOPE_SIGNAL_ALTERNATING) trigger_suchen(&a->signal, h);
    if (h->modus == EH_EINZEL) h->holdoff_us = 0; /* nur eine Aufnahme */

    const double dauer = signal_dauer_us(&a->signal);
    const scope_realized_channel_t *r = a->realized;
#define PAR a->parameters
#define UEBERBLICK(vor, nach, zweck) h->ansicht[0] = ansicht(vor, nach, zweck)
#define DETAIL(vor, nach, zweck) h->ansicht[1] = ansicht(vor, nach, zweck)
    switch (a->lesson->id) {
    case SCOPE_LESSON_PERIODIC:
    case SCOPE_LESSON_TACHOMETER:
        UEBERBLICK(0, 3 * dauer, "Signal erkennen, mehrere Perioden");
        DETAIL(0, dauer, "Eine Periode groß: Periodendauer und HIGH-Zeit messen");
        break;
    case SCOPE_LESSON_PULSE_WIDTH:
        UEBERBLICK(0, dauer, "Eine Periode: LOW-Zeit messen");
        DETAIL(0, high_us(&a->signal.data.pwm), "HIGH-Puls groß: HIGH-Zeit messen");
        break;
    case SCOPE_LESSON_BURST:
        UEBERBLICK(0, dauer, "Bis zum nächsten Paket: Low-Pause messen");
        DETAIL(0, dauer - PAR.burst.pause_ms * 1000.0, "Ein Paket: Pulse zählen, Dauer messen");
        break;
    case SCOPE_LESSON_MISSING_PULSE:
        UEBERBLICK(0, dauer, "Eine Folge: Pulse zählen");
        DETAIL(2.0 * r[0].period_us, r[0].period_us, "Links vom Trigger die Lücke, rechts eine normale Periode");
        break;
    case SCOPE_LESSON_SERVO:
        UEBERBLICK(0, dauer, "Zwei Pulse: Wiederholperiode messen");
        DETAIL(0, r[0].high_time_us, "Ein Puls: Pulsbreite messen");
        break;
    case SCOPE_LESSON_BUTTON_BOUNCE:
        UEBERBLICK(0, PAR.button_bounce.duration_us * 2.5, "Prellen und stabiler Endpegel");
        DETAIL(0, PAR.button_bounce.duration_us, "Flanken zählen, Prelldauer messen");
        break;
    case SCOPE_LESSON_UART:
        UEBERBLICK(0, 10.0 * r[0].period_us, "Startbit, 8 Datenbits, Stoppbit");
        DETAIL(0, 3.0 * r[0].period_us, "Die ersten Bits: Bitzeit messen");
        break;
    case SCOPE_LESSON_ALTERNATING: {
        double langsam = periode_us(&a->signal.data.alternating.state_a);
        double b = periode_us(&a->signal.data.alternating.state_b);
        UEBERBLICK(0, dauer, "Aufnehmen und stoppen. Dann hineinzoomen, bis der Wechsel sichtbar ist");
        DETAIL(0, 1.5 * (langsam > b ? langsam : b), "Frequenz messen, mehrmals Single drücken für A und B");
        break;
    }
    case SCOPE_LESSON_TRIGGER_RESPONSE: {
        double antwort_ende = PAR.trigger_response.delay_us + (double)PAR.trigger_response.response_width_us;
        UEBERBLICK(0, antwort_ende > r[0].high_time_us ? antwort_ende : r[0].high_time_us,
                   "Beide Pulse: Reaktionszeit und Antwortbreite");
        DETAIL(0, r[0].high_time_us, "Trigger-Puls auf CH1: Breite messen");
        break;
    }
    case SCOPE_LESSON_PHASE_SHIFT:
        UEBERBLICK(0, 2.0 * dauer, "Zwei Perioden: Periodendauer messen");
        DETAIL(0, PAR.phase_shift.delay_us, "Von CH1 steigend bis CH2 steigend: Zeitversatz");
        break;
    case SCOPE_LESSON_FREQUENCY_DIVIDER:
        UEBERBLICK(0, 2.0 * dauer, "Zwei Ausgangsperioden auf CH2");
        DETAIL(0, r[0].period_us, "Eine Eingangsperiode auf CH1 messen");
        break;
    case SCOPE_LESSON_ULTRASONIC:
        UEBERBLICK(0, PAR.ultrasonic.echo_delay_us + (double)r[1].high_time_us, "Echo auf CH2: Pulsbreite messen");
        DETAIL(0, PAR.ultrasonic.echo_delay_us, "Trigger bis Echo: Verzögerung messen");
        break;
    case SCOPE_LESSON_GATED_PWM:
        UEBERBLICK(0, r[0].high_time_us, "Ganzes Fenster: Freigabedauer, Pulse zählen");
        DETAIL(0, PAR.gated_pwm.start_delay_us, "CH1 steigend bis erster Puls auf CH2");
        break;
    case SCOPE_LESSON_QUADRATURE:
        UEBERBLICK(0, 2.0 * dauer, "Zwei Perioden: Periodendauer messen");
        DETAIL(PAR.quadrature.quarter_period_us, PAR.quadrature.quarter_period_us,
               "Kommt CH2 vor oder nach CH1? Versatz messen");
        break;
    case SCOPE_LESSON_GLITCH:
        UEBERBLICK(0, dauer, "Von Störung zu Störung: Störintervall");
        DETAIL(0, PAR.glitch.glitch_us, "Die Störung groß: Breite messen");
        break;
    case SCOPE_LESSON_MANCHESTER:
        /* Die erste steigende Flanke liegt am Anfang oder in der Mitte eines Bits */
        UEBERBLICK(2.0 * PAR.manchester.bit_us, 8.0 * PAR.manchester.bit_us, "Alle 8 Bits");
        DETAIL(0, 2.0 * PAR.manchester.bit_us, "Bitzeit messen: Abstand zweier Bitmitten");
        break;
    case SCOPE_LESSON_NEOPIXEL: {
        double bit = (dauer - 240.0) / 8.0;
        UEBERBLICK(0, 8 * bit, "Alle 8 Bits: kurz = 0, lang = 1");
        DETAIL(0, 3 * bit, "Einzelne Pulse: kurze und lange HIGH-Zeit");
        break;
    }
    case SCOPE_LESSON_PWM_DAC:
        UEBERBLICK(0, dauer, "Alle vier Stufen: Stufendauer messen");
        DETAIL(0, 1e6 / PAR.pwm_dac.carrier_hz, "Ein Puls: Trägerperiode und Tastgrad");
        break;
    case SCOPE_LESSON_SPI: {
        double takt = 1e6 / PAR.spi.clock_hz;
        UEBERBLICK(takt, 7.5 * takt, "Alle 8 Takte: Byte ablesen");
        DETAIL(0.6 * takt, 2.1 * takt, "Setup-Zeit: MOSI-Wechsel bis zur nächsten steigenden Taktflanke");
        break;
    }
    case SCOPE_LESSON_STEPPER:
        UEBERBLICK(0, dauer - 2000.0, "Alle Schritte zählen");
        DETAIL(0, PAR.stepper.dir_setup_us, "CH2 steigend bis erster Schritt auf CH1");
        break;
    case SCOPE_LESSON_I2C: {
        double takt = 1e6 / PAR.i2c.clock_hz;
        UEBERBLICK(0, 9.5 * takt, "START, 8 Bits und ACK");
        DETAIL(0, 2.5 * takt, "Startbedingung und erste Takte: SCL-Frequenz");
        break;
    }
    case SCOPE_LESSON_DEADTIME:
        UEBERBLICK(0, 2.0 * dauer, "Zwei Perioden: Schaltfrequenz, Pulsbreite");
        DETAIL(0, PAR.deadtime.deadtime_us, "CH1 fällt, CH2 steigt: Totzeit dazwischen");
        break;
    default:
        UEBERBLICK(0, dauer, "");
        DETAIL(0, dauer, "");
        break;
    }
#undef PAR
#undef UEBERBLICK
#undef DETAIL
}

/* ---------- Texte ---------- */

void eh_zahl_text(double wert, int stellen, char *aus, size_t groesse)
{
    int n = snprintf(aus, groesse, "%.*f", stellen, wert);
    if (n <= 0 || (size_t)n >= groesse) return;
    char *punkt = strchr(aus, '.');
    if (!punkt) return;
    char *ende = aus + strlen(aus) - 1;
    while (ende > punkt && *ende == '0') *ende-- = 0;
    if (ende == punkt) *punkt = 0;
    else *punkt = ',';
}

void eh_zeit_text(double us, char *aus, size_t groesse)
{
    char zahl[24];
    const char *einheit = "µs";
    if (us >= 1e6 * (1 - 1e-9)) { us /= 1e6; einheit = "s"; }
    else if (us >= 1e3 * (1 - 1e-9)) { us /= 1e3; einheit = "ms"; }
    eh_zahl_text(us, 3, zahl, sizeof(zahl));
    snprintf(aus, groesse, "%s %s", zahl, einheit);
}
