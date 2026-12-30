/* Signalausgabe: gleichmäßige PWM über LEDC, Pegelfolgen über RMT.
 * LEDC-Timer 1 und Kanal 2 gehören dem Hintergrundlicht (board.c).
 * Beides läuft in Hardware, die Oberfläche stört das Zeitverhalten nicht. */
#include "signal_ausgabe.h"

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/rmt_tx.h"
#include "esp_check.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "pins.h"
#include "rmt_folge.h"

static const char *TAG = "SIGNAL";
static const gpio_num_t ausgang[2] = { PIN_CH1, PIN_CH2 };

typedef struct {
    rmt_channel_handle_t kanal;
    rmt_encoder_handle_t kodierer;
    rmt_symbol_word_t zeichen[RMT_MAX_ZEICHEN];
    size_t anzahl;
    bool an;
} rmt_ausgang_t;

static rmt_ausgang_t rmt[2];
static rmt_sync_manager_handle_t gleichstart;
static int pwm_kanaele; /* 0 = PWM aus */
static uint32_t pwm_bits;
static esp_timer_handle_t wechsel_timer;
static scope_alternating_spec_t wechsel;
static bool zustand_b;

static esp_err_t ausgang_low(gpio_num_t pin)
{
    ESP_RETURN_ON_ERROR(gpio_reset_pin(pin), TAG, "Pin zurücksetzen");
    ESP_RETURN_ON_ERROR(gpio_set_level(pin, 0), TAG, "Pegel");
    return gpio_set_direction(pin, GPIO_MODE_OUTPUT);
}

static uint32_t pwm_wert(uint8_t prozent)
{
    return ((1UL << pwm_bits) * prozent + 50U) / 100U;
}

static void wechsel_takt(void *arg)
{
    (void)arg;
    zustand_b = !zustand_b;
    const scope_pwm_spec_t *z = zustand_b ? &wechsel.state_b : &wechsel.state_a;
    ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, z->frequency_hz);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, pwm_wert(z->duty_percent));
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

static esp_err_t pwm_start(const scope_pwm_spec_t *pwm, uint32_t hoechste_frequenz, int kanaele)
{
    /* Quarztakt 40 MHz: so viele Stufen wie möglich, damit der Tastgrad genau ist */
    pwm_bits = 14;
    while (pwm_bits > 1 && ((uint64_t)hoechste_frequenz << pwm_bits) > 40000000ULL) --pwm_bits;
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = (ledc_timer_bit_t)pwm_bits,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = pwm->frequency_hz,
        .clk_cfg = LEDC_USE_XTAL_CLK,
    };
    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer), TAG, "PWM-Timer");
    for (int k = 0; k < kanaele; ++k) { /* gleicher Timer, also gleiche Phase */
        const ledc_channel_config_t kanal = {
            .gpio_num = ausgang[k],
            .speed_mode = LEDC_LOW_SPEED_MODE,
            .channel = (ledc_channel_t)(LEDC_CHANNEL_0 + k),
            .timer_sel = LEDC_TIMER_0,
            .duty = pwm_wert(pwm->duty_percent),
        };
        ESP_RETURN_ON_ERROR(ledc_channel_config(&kanal), TAG, "PWM-Kanal");
        pwm_kanaele = k + 1;
    }
    return ESP_OK;
}

static esp_err_t folgen_start(const scope_timeline_spec_t *folgen, size_t anzahl)
{
    for (size_t k = 0; k < anzahl; ++k) {
        rmt_ausgang_t *a = &rmt[k];
        rmt_zeichen_t z[RMT_MAX_ZEICHEN];
        a->anzahl = rmt_folge(&folgen[k], z);
        ESP_RETURN_ON_FALSE(a->anzahl > 0, ESP_ERR_INVALID_SIZE, TAG, "Folge %u passt nicht", (unsigned)k);
        for (size_t i = 0; i < a->anzahl; ++i) {
            a->zeichen[i] = (rmt_symbol_word_t){
                .level0 = z[i].pegel0, .duration0 = z[i].dauer0,
                .level1 = z[i].pegel1, .duration1 = z[i].dauer1,
            };
        }
        const rmt_tx_channel_config_t cfg = {
            .gpio_num = ausgang[k],
            .clk_src = RMT_CLK_SRC_DEFAULT,
            .resolution_hz = 1000000,
            .mem_block_symbols = RMT_BLOCK,
            .trans_queue_depth = 1,
        };
        ESP_RETURN_ON_ERROR(rmt_new_tx_channel(&cfg, &a->kanal), TAG, "RMT-Kanal");
        const rmt_copy_encoder_config_t kopie = {};
        ESP_RETURN_ON_ERROR(rmt_new_copy_encoder(&kopie, &a->kodierer), TAG, "RMT-Kodierer");
        ESP_RETURN_ON_ERROR(rmt_enable(a->kanal), TAG, "RMT ein");
        a->an = true;
    }
    if (anzahl == 2) { /* Beide Kanäle starten im selben Takt */
        const rmt_channel_handle_t kanaele[] = { rmt[0].kanal, rmt[1].kanal };
        const rmt_sync_manager_config_t cfg = { .tx_channel_array = kanaele, .array_size = 2 };
        ESP_RETURN_ON_ERROR(rmt_new_sync_manager(&cfg, &gleichstart), TAG, "Gleichstart");
    }
    const rmt_transmit_config_t senden = { .loop_count = -1 };
    for (size_t k = 0; k < anzahl; ++k) {
        ESP_RETURN_ON_ERROR(rmt_transmit(rmt[k].kanal, rmt[k].kodierer, rmt[k].zeichen,
                                         rmt[k].anzahl * sizeof(rmt[k].zeichen[0]), &senden),
                            TAG, "RMT senden");
    }
    return ESP_OK;
}

esp_err_t signal_init(void)
{
    const esp_timer_create_args_t cfg = { .callback = wechsel_takt, .name = "wechsel" };
    ESP_RETURN_ON_ERROR(esp_timer_create(&cfg, &wechsel_timer), TAG, "Timer");
    return signal_stopp();
}

esp_err_t signal_stopp(void)
{
    esp_err_t erster = ESP_OK, e;
#define MERKE(aufruf) do { e = (aufruf); if (e != ESP_OK && erster == ESP_OK) erster = e; } while (0)
    /* Wartet, bis ein gerade laufender Zustandswechsel fertig ist */
    if (esp_timer_is_active(wechsel_timer)) MERKE(esp_timer_stop_blocking(wechsel_timer, portMAX_DELAY));
    if (gleichstart) { MERKE(rmt_del_sync_manager(gleichstart)); gleichstart = NULL; }
    for (size_t k = 0; k < 2; ++k) {
        rmt_ausgang_t *a = &rmt[k];
        if (a->an) { MERKE(rmt_disable(a->kanal)); a->an = false; }
        if (a->kanal) { MERKE(rmt_del_channel(a->kanal)); a->kanal = NULL; }
        if (a->kodierer) { MERKE(rmt_del_encoder(a->kodierer)); a->kodierer = NULL; }
    }
    while (pwm_kanaele > 0) MERKE(ledc_stop(LEDC_LOW_SPEED_MODE, (ledc_channel_t)(LEDC_CHANNEL_0 + --pwm_kanaele), 0));
    MERKE(ausgang_low(ausgang[0]));
    MERKE(ausgang_low(ausgang[1]));
#undef MERKE
    return erster;
}

esp_err_t signal_rechteck(uint32_t hertz, uint8_t prozent)
{
    ESP_RETURN_ON_ERROR(signal_stopp(), TAG, "Stopp vor Rechteck");
    const scope_pwm_spec_t pwm = { .frequency_hz = hertz, .duty_percent = prozent };
    esp_err_t e = pwm_start(&pwm, hertz, 2);
    if (e != ESP_OK) signal_stopp();
    return e;
}

esp_err_t signal_start(const scope_signal_spec_t *signal)
{
    ESP_RETURN_ON_ERROR(signal_stopp(), TAG, "Stopp vor neuem Signal");
    esp_err_t e = ESP_ERR_NOT_SUPPORTED;
    switch (signal->kind) {
    case SCOPE_SIGNAL_PWM:
        e = pwm_start(&signal->data.pwm, signal->data.pwm.frequency_hz, 1);
        break;
    case SCOPE_SIGNAL_SEQUENCE:
        e = folgen_start(&signal->data.sequence.timeline, 1);
        break;
    case SCOPE_SIGNAL_SEQUENCE_PAIR:
        e = folgen_start(signal->data.pair.channels, 2);
        break;
    case SCOPE_SIGNAL_ALTERNATING: {
        wechsel = signal->data.alternating;
        zustand_b = false;
        uint32_t fa = wechsel.state_a.frequency_hz, fb = wechsel.state_b.frequency_hz;
        e = pwm_start(&wechsel.state_a, fa > fb ? fa : fb, 1);
        if (e == ESP_OK) e = esp_timer_start_periodic(wechsel_timer, wechsel.state_duration_ms * 1000ULL);
        break;
    }
    }
    if (e != ESP_OK) signal_stopp();
    return e;
}
