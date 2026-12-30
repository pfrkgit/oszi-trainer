#pragma once
/* Umrechnung einer Pegelfolge in RMT-Zeichen. Ohne Treiber, damit am PC testbar. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "scopebuddy_lessons.h"

/* Ein RMT-Block des ESP32-S3 hat 48 Zeichen. In der Endlosschleife muss alles
 * samt Endezeichen hineinpassen. */
#define RMT_BLOCK 48
#define RMT_MAX_ZEICHEN (RMT_BLOCK - 1)
#define RMT_MAX_DAUER 32767U

typedef struct {
    bool pegel0, pegel1;
    uint16_t dauer0, dauer1;
} rmt_zeichen_t;

/* Anzahl der Zeichen oder 0, wenn die Folge leer ist oder nicht passt. */
size_t rmt_folge(const scope_timeline_spec_t *folge, rmt_zeichen_t aus[RMT_MAX_ZEICHEN]);
