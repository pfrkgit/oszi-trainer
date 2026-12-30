/* Guition ESP32-4848S040: ST7701 am RGB-Bus, Touch GT911.
 * Startsequenz und Zeiten nach Arduino_GFX (moononournation, BSD-Lizenz):
 * st7701_type9_init_operations und Gerät ESP32_4848S040_86BOX_GUITION. */
#include "board.h"

#include <stdio.h>
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "driver/temperature_sensor.h"
#include "esp_check.h"
#include "esp_lcd_panel_io_additions.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_st7701.h"
#include "esp_lcd_touch_gt911.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pins.h"
#include "soc/soc.h"
#include "soc/usb_serial_jtag_reg.h"

static const char *TAG = "BOARD";

#define B(...) (const uint8_t[]){ __VA_ARGS__ }, sizeof((const uint8_t[]){ __VA_ARGS__ })
static const st7701_lcd_init_cmd_t startsequenz[] = {
    { 0xFF, B(0x77, 0x01, 0x00, 0x00, 0x10), 0 },
    { 0xC0, B(0x3B, 0x00), 0 },
    { 0xC1, B(0x0D, 0x02), 0 },
    { 0xC2, B(0x31, 0x05), 0 },
    { 0xCD, B(0x00), 0 },
    { 0xB0, B(0x00, 0x11, 0x18, 0x0E, 0x11, 0x06, 0x07, 0x08, 0x07, 0x22, 0x04, 0x12, 0x0F, 0xAA, 0x31, 0x18), 0 },
    { 0xB1, B(0x00, 0x11, 0x19, 0x0E, 0x12, 0x07, 0x08, 0x08, 0x08, 0x22, 0x04, 0x11, 0x11, 0xA9, 0x32, 0x18), 0 },
    { 0xFF, B(0x77, 0x01, 0x00, 0x00, 0x11), 0 },
    { 0xB0, B(0x60), 0 },
    { 0xB1, B(0x32), 0 },
    { 0xB2, B(0x07), 0 },
    { 0xB3, B(0x80), 0 },
    { 0xB5, B(0x49), 0 },
    { 0xB7, B(0x85), 0 },
    { 0xB8, B(0x21), 0 },
    { 0xC1, B(0x78), 0 },
    { 0xC2, B(0x78), 0 },
    { 0xE0, B(0x00, 0x1B, 0x02), 0 },
    { 0xE1, B(0x08, 0xA0, 0x00, 0x00, 0x07, 0xA0, 0x00, 0x00, 0x00, 0x44, 0x44), 0 },
    { 0xE2, B(0x11, 0x11, 0x44, 0x44, 0xED, 0xA0, 0x00, 0x00, 0xEC, 0xA0, 0x00, 0x00), 0 },
    { 0xE3, B(0x00, 0x00, 0x11, 0x11), 0 },
    { 0xE4, B(0x44, 0x44), 0 },
    { 0xE5, B(0x0A, 0xE9, 0xD8, 0xA0, 0x0C, 0xEB, 0xD8, 0xA0, 0x0E, 0xED, 0xD8, 0xA0, 0x10, 0xEF, 0xD8, 0xA0), 0 },
    { 0xE6, B(0x00, 0x00, 0x11, 0x11), 0 },
    { 0xE7, B(0x44, 0x44), 0 },
    { 0xE8, B(0x09, 0xE8, 0xD8, 0xA0, 0x0B, 0xEA, 0xD8, 0xA0, 0x0D, 0xEC, 0xD8, 0xA0, 0x0F, 0xEE, 0xD8, 0xA0), 0 },
    { 0xEB, B(0x02, 0x00, 0xE4, 0xE4, 0x88, 0x00, 0x40), 0 },
    { 0xEC, B(0x3C, 0x00), 0 },
    { 0xED, B(0xAB, 0x89, 0x76, 0x54, 0x02, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x20, 0x45, 0x67, 0x98, 0xBA), 0 },
    { 0xFF, B(0x77, 0x01, 0x00, 0x00, 0x13), 0 },
    { 0xE5, B(0xE4), 0 },
    { 0xFF, B(0x77, 0x01, 0x00, 0x00, 0x00), 0 },
    { 0x11, NULL, 0, 120 },
    { 0x29, NULL, 0, 0 },
};

/* Alle LEDC-Timer müssen denselben Takt nutzen, deshalb Quarz wie in signal_ausgabe.c */
#define LICHT_BIT 13
#define LICHT_HZ 150 /* so auch in der ESPHome-Vorlage für dieses Board */
static temperature_sensor_handle_t thermometer;
static char i2c_text[96] = "keine";

static esp_err_t licht_start(void)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = (ledc_timer_bit_t)LICHT_BIT,
        .timer_num = LEDC_TIMER_1,
        .freq_hz = LICHT_HZ,
        .clk_cfg = LEDC_USE_XTAL_CLK,
    };
    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer), TAG, "Licht-Timer");
    const ledc_channel_config_t kanal = {
        .gpio_num = PIN_LCD_LICHT,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_2,
        .timer_sel = LEDC_TIMER_1,
        .duty = 0,
    };
    return ledc_channel_config(&kanal);
}

void board_licht(uint8_t prozent)
{
    if (prozent > 100) prozent = 100;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2, (1UL << LICHT_BIT) * prozent / 100U);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_2);
}

static esp_err_t thermometer_start(void)
{
    const temperature_sensor_config_t cfg = TEMPERATURE_SENSOR_CONFIG_DEFAULT(-10, 80);
    ESP_RETURN_ON_ERROR(temperature_sensor_install(&cfg, &thermometer), TAG, "Thermometer");
    return temperature_sensor_enable(thermometer);
}

bool board_chip_temperatur(float *grad)
{
    return thermometer && temperature_sensor_get_celsius(thermometer, grad) == ESP_OK;
}

const char *board_i2c(void) { return i2c_text; }

/* Zeigt, ob außer dem Touch noch etwas am Bus hängt, etwa ein Sensor */
static void i2c_suchen(i2c_master_bus_handle_t bus, uint16_t touch)
{
    size_t n = 0;
    for (uint16_t a = 0x08; a < 0x78; ++a) {
        if (i2c_master_probe(bus, a, 20) != ESP_OK || n > sizeof(i2c_text) - 16) continue;
        n += (size_t)snprintf(i2c_text + n, sizeof(i2c_text) - n, "%s0x%02X%s", n ? ", " : "", a, a == touch ? " (Touch)" : "");
    }
    ESP_LOGI(TAG, "I2C: %s", i2c_text);
}

static esp_err_t display_start(esp_lcd_panel_handle_t *panel)
{
    const spi_line_config_t leitungen = {
        .cs_io_type = IO_TYPE_GPIO, .cs_gpio_num = PIN_LCD_CS,
        .scl_io_type = IO_TYPE_GPIO, .scl_gpio_num = PIN_LCD_SCK,
        .sda_io_type = IO_TYPE_GPIO, .sda_gpio_num = PIN_LCD_SDA,
    };
    const esp_lcd_panel_io_3wire_spi_config_t spi = ST7701_PANEL_IO_3WIRE_SPI_CONFIG(leitungen, 0);
    esp_lcd_panel_io_handle_t io;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_3wire_spi(&spi, &io), TAG, "3-Draht-SPI");

    const esp_lcd_rgb_panel_config_t rgb = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .timings = {
            .pclk_hz = 12 * 1000 * 1000,
            .h_res = LCD_BREITE, .v_res = LCD_HOEHE,
            .hsync_front_porch = 10, .hsync_pulse_width = 8, .hsync_back_porch = 50,
            .vsync_front_porch = 10, .vsync_pulse_width = 8, .vsync_back_porch = 20,
        },
        .data_width = 16,
        .in_color_format = LCD_COLOR_FMT_RGB565,
        .out_color_format = LCD_COLOR_FMT_RGB565,
        .num_fbs = 2,
        .bounce_buffer_size_px = LCD_BREITE * 10,
        .hsync_gpio_num = PIN_LCD_HSYNC, .vsync_gpio_num = PIN_LCD_VSYNC,
        .de_gpio_num = PIN_LCD_DE, .pclk_gpio_num = PIN_LCD_PCLK, .disp_gpio_num = -1,
        .data_gpio_nums = PINS_LCD_DATEN,
        .flags.fb_in_psram = true,
    };
    const st7701_vendor_config_t st7701 = {
        .init_cmds = startsequenz,
        .init_cmds_size = sizeof(startsequenz) / sizeof(startsequenz[0]),
        .rgb_config = &rgb,
    };
    const esp_lcd_panel_dev_config_t cfg = {
        .reset_gpio_num = -1,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 18, /* Glas ist mit 18 Bit verdrahtet, genutzt werden 16 */
        .vendor_config = (void *)&st7701,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_st7701(io, &cfg, panel), TAG, "ST7701");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(*panel), TAG, "Reset");
    return esp_lcd_panel_init(*panel);
}

static esp_err_t touch_start(lv_display_t *anzeige)
{
    const i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = PIN_TOUCH_SDA, .scl_io_num = PIN_TOUCH_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_cfg, &bus), TAG, "Touch-I2C");
    /* Ohne Reset-Leitung legt der GT911 selbst fest, unter welcher Adresse er antwortet */
    uint16_t adresse = 0;
    for (int i = 0; i < 20 && adresse == 0; ++i) {
        if (i2c_master_probe(bus, 0x5D, 50) == ESP_OK) adresse = 0x5D;
        else if (i2c_master_probe(bus, 0x14, 50) == ESP_OK) adresse = 0x14;
        else vTaskDelay(pdMS_TO_TICKS(50));
    }
    ESP_RETURN_ON_FALSE(adresse, ESP_ERR_NOT_FOUND, TAG, "Kein GT911 an 0x5D oder 0x14");

    i2c_suchen(bus, adresse);

    esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
    io_cfg.dev_addr = adresse;
    io_cfg.scl_speed_hz = 400000;
    esp_lcd_panel_io_handle_t io;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(bus, &io_cfg, &io), TAG, "Touch-IO");
    const esp_lcd_touch_config_t cfg = {
        .x_max = LCD_BREITE, .y_max = LCD_HOEHE,
        .rst_gpio_num = GPIO_NUM_NC, .int_gpio_num = GPIO_NUM_NC,
    };
    esp_lcd_touch_handle_t touch;
    ESP_RETURN_ON_ERROR(esp_lcd_touch_new_i2c_gt911(io, &cfg, &touch), TAG, "GT911");
    const lvgl_port_touch_cfg_t port = { .disp = anzeige, .handle = touch };
    return lvgl_port_add_touch(&port) ? ESP_OK : ESP_ERR_NO_MEM;
}

esp_err_t board_start(bool *touch_ok)
{
    ESP_RETURN_ON_ERROR(licht_start(), TAG, "Licht");
    if (thermometer_start() != ESP_OK) thermometer = NULL; /* geht auch ohne */
    /* GPIO19 und 20 sind ab Werk der USB-Anschluss des Chips, hier Touch und Display.
     * Dessen Pull-up an GPIO20 abschalten. Geflasht wird über den CH340C. */
    CLEAR_PERI_REG_MASK(USB_SERIAL_JTAG_CONF0_REG, USB_SERIAL_JTAG_DP_PULLUP);

    esp_lcd_panel_handle_t panel;
    ESP_RETURN_ON_ERROR(display_start(&panel), TAG, "Display");
    lvgl_port_cfg_t port = ESP_LVGL_PORT_INIT_CONFIG();
    port.task_stack = 16384;
    ESP_RETURN_ON_ERROR(lvgl_port_init(&port), TAG, "LVGL");
    const lvgl_port_display_cfg_t anzeige_cfg = {
        .panel_handle = panel,
        .buffer_size = LCD_BREITE * LCD_HOEHE,
        .double_buffer = true,
        .hres = LCD_BREITE, .vres = LCD_HOEHE,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .flags = { .buff_spiram = true, .direct_mode = true },
    };
    const lvgl_port_display_rgb_cfg_t rgb_cfg = { .flags = { .bb_mode = true, .avoid_tearing = true } };
    lv_display_t *anzeige = lvgl_port_add_disp_rgb(&anzeige_cfg, &rgb_cfg);
    ESP_RETURN_ON_FALSE(anzeige, ESP_ERR_NO_MEM, TAG, "Anzeige");
    esp_err_t e = touch_start(anzeige);
    if (e != ESP_OK) ESP_LOGE(TAG, "Touch fehlt: %s", esp_err_to_name(e));
    *touch_ok = e == ESP_OK;
    return ESP_OK;
}
