#include "rmt_folge.h"

size_t rmt_folge(const scope_timeline_spec_t *folge, rmt_zeichen_t aus[RMT_MAX_ZEICHEN])
{
    bool pegel[RMT_MAX_ZEICHEN * 2];
    uint16_t dauer[RMT_MAX_ZEICHEN * 2];
    size_t n = 0;
    for (size_t i = 0; i < folge->segment_count; ++i) {
        uint32_t rest = folge->segments[i].duration_us;
        if (rest == 0) return 0;
        while (rest > 0) {
            if (n >= RMT_MAX_ZEICHEN * 2) return 0;
            uint32_t teil = rest > RMT_MAX_DAUER ? RMT_MAX_DAUER : rest;
            pegel[n] = folge->segments[i].level;
            dauer[n++] = (uint16_t)teil;
            rest -= teil;
        }
    }
    if (n == 0) return 0;
    if (n & 1U) { /* Ein Zeichen hat immer zwei Hälften: längsten Abschnitt teilen */
        size_t lang = 0;
        for (size_t i = 1; i < n; ++i) if (dauer[i] > dauer[lang]) lang = i;
        if (dauer[lang] < 2 || n >= RMT_MAX_ZEICHEN * 2) return 0;
        for (size_t i = n; i > lang; --i) { pegel[i] = pegel[i - 1]; dauer[i] = dauer[i - 1]; }
        dauer[lang] = (uint16_t)(dauer[lang] / 2U);
        dauer[lang + 1] = (uint16_t)(dauer[lang + 1] - dauer[lang]);
        ++n;
    }
    for (size_t i = 0; i < n / 2; ++i) {
        aus[i] = (rmt_zeichen_t){ pegel[2 * i], pegel[2 * i + 1], dauer[2 * i], dauer[2 * i + 1] };
    }
    return n / 2;
}
