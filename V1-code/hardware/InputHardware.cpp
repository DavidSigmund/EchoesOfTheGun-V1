#include "InputHardware.hpp"

#include <cstdio>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "driver/adc.h"
#include "esp_rom_sys.h"

// config constants
static constexpr i2c_port_t I2C_PORT = I2C_NUM_0;
static constexpr gpio_num_t SDA_PIN  = GPIO_NUM_22;
static constexpr gpio_num_t SCL_PIN  = GPIO_NUM_21;
static constexpr uint32_t   I2C_FREQ = 50000;

static constexpr uint8_t ADS_ADDR   = 0x48;
static constexpr uint8_t REG_CONV   = 0x00;
static constexpr uint8_t REG_CONFIG = 0x01;

static constexpr uint8_t PCF8575_ADDR = 0x20;

static constexpr adc1_channel_t SENSOR_CHANNEL = ADC1_CHANNEL_7;

// ADS1115 helper - generate config for single-shot channel read
static inline uint16_t cfgSingleShotChannel(int channel) {
    return (1<<15) | ((0b100 + channel) << 12) | (0b001 << 9) | (1<<8) | (0b101<<5) | 0b11;
}

static esp_err_t i2cInit() {
    i2c_config_t config{};
    config.mode = I2C_MODE_MASTER;
    config.sda_io_num = SDA_PIN;
    config.scl_io_num = SCL_PIN;
    config.sda_pullup_en = GPIO_PULLUP_ENABLE;
    config.scl_pullup_en = GPIO_PULLUP_ENABLE;
    config.master.clk_speed = I2C_FREQ;

    esp_err_t err = i2c_param_config(I2C_PORT, &config);
    if (err != ESP_OK) return err;
    
    return i2c_driver_install(I2C_PORT, I2C_MODE_MASTER, 0, 0, 0);
}

static esp_err_t adsWriteConfig(uint16_t cfg) {
    uint8_t writeData[3] = { REG_CONFIG, (uint8_t)(cfg >> 8), (uint8_t)cfg };

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (ADS_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write(cmd, writeData, sizeof(writeData), true);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(I2C_PORT, cmd, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(cmd);
    return ret;
}

static esp_err_t adsReadRaw(int16_t& out) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (ADS_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, REG_CONV, true);

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (ADS_ADDR << 1) | I2C_MASTER_READ, true);
    
    uint8_t highByte = 0, lowByte = 0;
    i2c_master_read_byte(cmd, &highByte, I2C_MASTER_ACK);
    i2c_master_read_byte(cmd, &lowByte, I2C_MASTER_NACK);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(I2C_PORT, cmd, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(cmd);

    if (ret == ESP_OK) {
        out = (int16_t)((highByte << 8) | lowByte);
    }
    return ret;
}

// read single-shot conversion with fixed delay
// 250 SPS => ~4ms conversion time, using 4.5ms delay
static esp_err_t adsReadSingleShotDelayed(int channel, int16_t& out) {
    esp_err_t err = adsWriteConfig(cfgSingleShotChannel(channel));
    if (err != ESP_OK) return err;

    esp_rom_delay_us(4500);

    return adsReadRaw(out);
}

static esp_err_t pcf8575ReadPorts(uint8_t& port0, uint8_t& port1) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (PCF8575_ADDR << 1) | I2C_MASTER_READ, true);
    i2c_master_read_byte(cmd, &port0, I2C_MASTER_ACK);
    i2c_master_read_byte(cmd, &port1, I2C_MASTER_NACK);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(I2C_PORT, cmd, pdMS_TO_TICKS(20));
    i2c_cmd_link_delete(cmd);
    return ret;
}

// public functions
esp_err_t InputHardware::init() {
    if (initiated) return ESP_OK;

    esp_err_t err = i2cInit();
    if (err != ESP_OK) return err;

    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(SENSOR_CHANNEL, ADC_ATTEN_DB_11);

    initiated = true;
    return ESP_OK;
}

esp_err_t InputHardware::update() {
    if (!initiated) return ESP_ERR_INVALID_STATE;

    int16_t temp = 0;

    // read all joystick axes
    if (adsReadSingleShotDelayed(0, temp) == ESP_OK) joystick1x = temp;
    if (adsReadSingleShotDelayed(1, temp) == ESP_OK) joystick1y = temp;
    if (adsReadSingleShotDelayed(2, temp) == ESP_OK) joystick2x = temp;
    if (adsReadSingleShotDelayed(3, temp) == ESP_OK) joystick2y = temp;

    // read port expander
    uint8_t p0 = port0, p1 = port1;
    if (pcf8575ReadPorts(p0, p1) == ESP_OK) {
        port0 = p0;
        port1 = p1;
    }

    // read sound sensor
    soundSensor = adc1_get_raw(SENSOR_CHANNEL);

    return ESP_OK;
}