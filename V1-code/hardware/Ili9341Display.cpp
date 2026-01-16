#include "Ili9341Display.hpp"
#include "../assets/font5x7.hpp"
#include "esp_log.h"

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_interface.h" 


Ili9341Display::Ili9341Display(int mosi, int sclk, int cs, int dc, int rst, int bl)
    : _mosi(mosi), _sclk(sclk), _cs(cs), _dc(dc), _rst(rst), _bl(bl) {}

Ili9341Display::~Ili9341Display() {
    if (backbuffer_) {
        heap_caps_free(backbuffer_);
        backbuffer_ = nullptr;
        backbuffer_len_ = 0;
    }
    backlightOff();
}

void Ili9341Display::init() {
    setupSPI();
    setupPanel();

    backbuffer_len_ = WIDTH * HEIGHT;
    backbuffer_ = static_cast<uint16_t*>(
        heap_caps_malloc(backbuffer_len_ * sizeof(uint16_t), MALLOC_CAP_DMA)
    );

    if (!backbuffer_) {
        ESP_LOGE(TAG, "Failed to allocate %d-byte backbuffer", (int)(backbuffer_len_ * sizeof(uint16_t)));
    } else {
        ESP_LOGI(TAG, "Backbuffer OK: %d bytes", (int)(backbuffer_len_ * sizeof(uint16_t)));
    }
    
    backlightOn();
}

void Ili9341Display::setupSPI() {
    spi_bus_config_t buscfg = {
        .mosi_io_num = _mosi,
        .miso_io_num = -1,
        .sclk_io_num = _sclk,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = WIDTH * HEIGHT * 2 + 8
    };

    ESP_LOGI(TAG, "Setup SPI bus");
    ESP_ERROR_CHECK(spi_bus_initialize(_host, &buscfg, SPI_DMA_CH_AUTO));

    esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = _cs,
        .dc_gpio_num = _dc,
        .spi_mode = 0,
        .pclk_hz = 30 * 1000 * 1000, 
        .trans_queue_depth = 10,
        .on_color_trans_done = NULL,
        .user_ctx = NULL,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8
    };

    ESP_LOGI(TAG, "Setup LCD panel IO to SPI");
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(_host, &io_config, &_io));
}

void Ili9341Display::setupPanel() {
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = _rst,
        .color_space = ESP_LCD_COLOR_SPACE_RGB,
        .bits_per_pixel = 16,
    };

    ESP_ERROR_CHECK(esp_lcd_new_panel_ili9341(_io, &panel_config, &_panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(_panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(_panel));

    // rotation
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(_panel, true));
    
    // mirror
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(_panel, false, false));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(_panel, 0, 0));

    ESP_LOGI(TAG, "ESP LCD panel setup done.");
}

void Ili9341Display::present() {
    if (_panel && backbuffer_) {
        esp_err_t err = esp_lcd_panel_draw_bitmap(_panel, 0, 0, WIDTH, HEIGHT, backbuffer_);
        
        // Slight delay before new draw transfer is done. 
        vTaskDelay(pdMS_TO_TICKS(41)); 

        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to draw bitmap: %s", esp_err_to_name(err));
        }
    } else {
        ESP_LOGE(TAG, "Panel or Backbuffer is NULL");
    }
}

void Ili9341Display::fillScreen(uint16_t color) {
    if (!hasBuffer()) {
        ESP_LOGE(TAG, "Backbuffer not allocated");
        return;
    }

    for (int i = 0; i < (int)backbuffer_len_; ++i) {
        backbuffer_[i] = color;
    }
}

void Ili9341Display::backlightOn() {
    if (_bl >= 0) {
        gpio_config_t io_conf = {
            .pin_bit_mask = (1ULL << _bl),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE
        };
        gpio_config(&io_conf);
        gpio_set_level(static_cast<gpio_num_t>(_bl), 1);
        ESP_LOGI(TAG, "Backlight turned on");
    }
}

void Ili9341Display::backlightOff() {
    if (_bl >= 0) {
        gpio_set_level(static_cast<gpio_num_t>(_bl), 0);
        ESP_LOGI(TAG, "Backlight turned off");
    }
}

// Color conversion for CYD (RBG565)
uint16_t Ili9341Display::rbg565(uint8_t r, uint8_t b, uint8_t g) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

void Ili9341Display::drawPixel(int x, int y, uint16_t color) {
    if ((unsigned)x >= (unsigned)WIDTH || (unsigned)y >= (unsigned)HEIGHT) {
        return; 
    }
    if (backbuffer_) {
        backbuffer_[y * WIDTH + x] = color;
    } else {
        ESP_LOGE(TAG, "No backbuffer. Cannot draw pixel.");
    }
}

void Ili9341Display::drawLine(int x0, int y0, int x1, int y1, uint16_t color) {
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true) {
        drawPixel(x0, y0, color); 
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

void Ili9341Display::drawRectangle(int x, int y, int w, int h, uint16_t color, bool fill) {
    int x2 = x + w - 1;
    int y2 = y + h - 1;
 
    if (fill) {
        for (int i = y; i <= y2; ++i) {
            drawLine(x, i, x2, i, color);
        }
    } else {
        drawLine(x,  y,  x2, y,  color); // Top
        drawLine(x,  y2, x2, y2, color); // Bottom
        drawLine(x,  y,  x,  y2, color); // Left
        drawLine(x2, y,  x2, y2, color); // Right
    }
}


static const FontChar* findChar(char c)
{
    const FontChar* fallback = nullptr;
    const int count = (int)(sizeof(font5x7) / sizeof(font5x7[0]));

    for (int i = 0; i < count; ++i) {
        if (font5x7[i].c == '?') fallback = &font5x7[i];
        if (font5x7[i].c == c)   return &font5x7[i];
    }
    return fallback;
}



void Ili9341Display::drawChar(int x, int y, char c, uint16_t color)
{
    const FontChar* fc = findChar(c);
    if (!fc) return;

    // Original: 5x7 (col 0..4, row 0..6)
    for (int col = 0; col < 5; ++col) {
        uint8_t bits = fc->data[col];
        for (int row = 0; row < 7; ++row) {
            if (bits & (1 << row)) {
                // Rotate 90° clockwise:
                int rx = x + (6 - row); // 7 wide
                int ry = y + col;       // 5 tall
                drawPixel(rx, ry, color);
            }
        }
    }
}

void Ili9341Display::drawText(int x, int y, const char* text, uint16_t color)
{
    int cy = y;
    while (*text && (cy + 7) < HEIGHT) {
        drawChar(x, cy, *text, color);
        cy += 8;
        ++text;
    }
}
