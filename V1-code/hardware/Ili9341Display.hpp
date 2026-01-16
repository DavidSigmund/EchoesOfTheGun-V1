#pragma once

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_ili9341.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"

/**
 * @file Ili9341Display.hpp
 * @brief Display driver wrapper for the ILI9341 LCD controller.
 *
 * Provides a high-level C++ interface for initializing the ILI9341 display,
 * drawing primitives, rendering text, and managing a backbuffer on ESP32.
 */

/**
 * @class Ili9341Display
 * @brief High-level display abstraction for an ILI9341-based LCD.
 *
 * Responsibilities:
 * - Initialize SPI and the ILI9341 panel
 * - Manage a backbuffer for flicker-free rendering
 * - Provide basic drawing primitives (pixels, lines, rectangles)
 * - Render characters and text
 * - Control display backlight
 */
class Ili9341Display {
public:
    /**
     * @brief Constructs an ILI9341 display driver.
     *
     * @param mosi GPIO pin for SPI MOSI
     * @param sclk GPIO pin for SPI clock
     * @param cs   GPIO pin for chip select
     * @param dc   GPIO pin for data/command select
     * @param rst  GPIO pin for display reset
     * @param bl   GPIO pin for backlight control
     */
    Ili9341Display(int mosi, int sclk, int cs, int dc, int rst, int bl);

    /**
     * @brief Destroys the display driver and frees allocated resources.
     */
    ~Ili9341Display();

    /** Display width in pixels (portrait orientation) */
    static constexpr int WIDTH = 240;

    /** Display height in pixels (portrait orientation) */
    static constexpr int HEIGHT = 320;

    /**
     * @brief Initializes the SPI bus, LCD panel, and backbuffer.
     *
     * Must be called once before any drawing operations.
     */
    void init();

    /**
     * @brief Fills the entire screen with a single color.
     *
     * @param color RGB565 color value
     */
    void fillScreen(uint16_t color);

    /**
     * @brief Turns the display backlight on.
     */
    void backlightOn();

    /**
     * @brief Turns the display backlight off.
     */
    void backlightOff();

    /**
     * @brief Converts RGB888 color values to RGB565 format.
     *
     * @param r Red component (0–255)
     * @param b Blue component (0–255)
     * @param g Green component (0–255)
     * @return RGB565 encoded color value
     */
    uint16_t rbg565(uint8_t r, uint8_t b, uint8_t g);

    // Drawing Primitives

    /**
     * @brief Draws a single pixel.
     *
     * @param x X position in pixels
     * @param y Y position in pixels
     * @param color RGB565 color value
     */
    void drawPixel(int x, int y, uint16_t color);

    /**
     * @brief Draws a line between two points.
     *
     * @param x0 Start X coordinate
     * @param y0 Start Y coordinate
     * @param x1 End X coordinate
     * @param y1 End Y coordinate
     * @param color RGB565 color value
     */
    void drawLine(int x0, int y0, int x1, int y1, uint16_t color);

    /**
     * @brief Draws a rectangle.
     *
     * @param x X position (top-left)
     * @param y Y position (top-left)
     * @param w Width in pixels
     * @param h Height in pixels
     * @param color RGB565 color value
     * @param fill Whether the rectangle should be filled
     */
    void drawRectangle(int x, int y, int w, int h, uint16_t color, bool fill = false);

    /**
     * @brief Draws a single character using the built-in font.
     *
     * @param x X position in pixels
     * @param y Y position in pixels
     * @param c ASCII character to draw
     * @param color RGB565 color value
     */
    void drawChar(int x, int y, char c, uint16_t color);

    /**
     * @brief Draws a null-terminated string.
     *
     * @param x Starting X position in pixels
     * @param y Starting Y position in pixels
     * @param text Null-terminated C string
     * @param color RGB565 color value
     */
    void drawText(int x, int y, const char* text, uint16_t color);

    /**
     * @brief Transfers the backbuffer contents to the display.
     *
     * This function blocks until the SPI transfer is complete.
     */
    void present();

private:
    /** Logging tag used by ESP-IDF */
    static constexpr const char* TAG = "EchoesOfTheGun";

    /** Flag set when an SPI transfer has completed */
    volatile bool transfer_done_ = true;

    // Pin configuration
    int _mosi, _sclk, _cs, _dc, _rst, _bl;

    /** SPI host used for the display */
    spi_host_device_t _host = SPI2_HOST;

    /** ESP-IDF panel IO handle */
    esp_lcd_panel_io_handle_t _io = nullptr;

    /** ESP-IDF panel handle */
    esp_lcd_panel_handle_t _panel = nullptr;

    // Backbuffer
    uint16_t* backbuffer_ = nullptr; /**< Pointer to the backbuffer in RAM */
    size_t    backbuffer_len_ = 0;   /**< Backbuffer size in bytes */

    /**
     * @brief Configures the SPI bus for the display.
     */
    void setupSPI();

    /**
     * @brief Initializes the ILI9341 panel.
     */
    void setupPanel();

    /**
     * @brief Callback invoked when an SPI transfer completes.
     *
     * @param panel_io Panel IO handle
     * @param edata Transfer event data
     * @param user_ctx User context pointer
     * @return true if a higher-priority task should be woken
     */
    static bool onTransferDone(esp_lcd_panel_io_handle_t panel_io,
                               esp_lcd_panel_io_event_data_t *edata,
                               void *user_ctx);

    /**
     * @brief Checks whether a backbuffer has been allocated.
     *
     * @return true if backbuffer exists, false otherwise
     */
    inline bool hasBuffer() const { return backbuffer_ != nullptr; }
};
