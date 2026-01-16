#pragma once

#include <cstdint>
#include "esp_err.h"

/**
 * @file InputHardware.hpp
 * @brief Abstraction layer for reading game input hardware.
 *
 * Provides access to joystick values, digital input ports,
 * and an analog sound sensor using ESP-IDF drivers.
 */

/**
 * @class InputHardware
 * @brief Handles input devices such as joysticks, buttons, and sensors.
 *
 * Responsibilities:
 * - Initialize input-related hardware
 * - Periodically update input states
 * - Provide raw and convenience accessors for game logic
 */
class InputHardware {
private:
    // last-read values

    int16_t joystick1x = 0; /**< Joystick 1 X-axis raw value */
    int16_t joystick1y = 0; /**< Joystick 1 Y-axis raw value */
    int16_t joystick2x = 0; /**< Joystick 2 X-axis raw value */
    int16_t joystick2y = 0; /**< Joystick 2 Y-axis raw value */

    uint8_t port0 = 0; /**< Digital input port 0 (bitwise access) */
    uint8_t port1 = 0; /**< Digital input port 1 (bitwise access) */

    int soundSensor = 0; /**< Raw sound sensor value */

    bool initiated = false; /**< Whether the hardware has been initialized */

public:
    /**
     * @brief Initializes all input hardware.
     *
     * Must be called once before update() or any getter functions.
     *
     * @return ESP_OK on success, ESP_ERR_* on failure
     */
    esp_err_t init();

    /**
     * @brief Updates the current input state.
     *
     * Reads all connected input devices and updates internal values.
     * Should be called once per game loop iteration.
     *
     * @return ESP_OK on success, ESP_ERR_* on failure
     */
    esp_err_t update();

    // getters (raw values)

    /// @return Joystick 1 X-axis raw value
    int16_t getJoystick1x() const { return joystick1x; }

    /// @return Joystick 1 Y-axis raw value
    int16_t getJoystick1y() const { return joystick1y; }

    /// @return Joystick 2 X-axis raw value
    int16_t getJoystick2x() const { return joystick2x; }

    /// @return Joystick 2 Y-axis raw value
    int16_t getJoystick2y() const { return joystick2y; }

    /// @return Raw digital input port 0 value
    uint8_t getPort0() const { return port0; }

    /// @return Raw digital input port 1 value
    uint8_t getPort1() const { return port1; }

    // convenience bit reads

    /**
     * @brief Reads bit 6 of digital port 0.
     *
     * Commonly used for a button or trigger input.
     *
     * @return true if bit 6 is set, false otherwise
     */
    bool p06() const { return (port0 >> 6) & 1; }

    /**
     * @brief Reads bit 7 of digital port 0.
     *
     * Commonly used for a button or trigger input.
     *
     * @return true if bit 7 is set, false otherwise
     */
    bool p07() const { return (port0 >> 7) & 1; }

    /**
     * @brief Returns the raw sound sensor value.
     *
     * @return Sound sensor reading
     */
    int getSoundSensor() const { return soundSensor; }
};
