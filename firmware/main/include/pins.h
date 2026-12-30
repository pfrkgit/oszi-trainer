#pragma once
/* Guition ESP32-4848S040, Platine V1.3. Quelle: doku/board-4848S040/anschluesse.md */

/* Signalausgänge an Buchsenleiste H1 */
#define PIN_CH1 40
#define PIN_CH2 2

#define TEXT_INNEN(x) #x
#define TEXT_VON(x) TEXT_INNEN(x)
#define NAME_CH1 "GPIO" TEXT_VON(PIN_CH1)
#define NAME_CH2 "GPIO" TEXT_VON(PIN_CH2)

/* Display ST7701: 3-Draht-SPI für den Start, danach RGB-Bus */
#define PIN_LCD_CS 39
#define PIN_LCD_SCK 48
#define PIN_LCD_SDA 47
#define PIN_LCD_PCLK 21
#define PIN_LCD_DE 18
#define PIN_LCD_VSYNC 17
#define PIN_LCD_HSYNC 16
#define PIN_LCD_LICHT 38
/* Reihenfolge B0..B4, G0..G5, R0..R4 */
#define PINS_LCD_DATEN { 4, 5, 6, 7, 15, 8, 20, 3, 46, 9, 10, 11, 12, 13, 14, 0 }

/* Touch GT911 */
#define PIN_TOUCH_SDA 19
#define PIN_TOUCH_SCL 45

#define LCD_BREITE 480
#define LCD_HOEHE 480
