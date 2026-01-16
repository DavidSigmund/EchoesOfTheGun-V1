#include "../hardware/Ili9341Display.hpp"
#include "../hardware/InputHardware.hpp"

#include "../game/Player.hpp"
#include "../game/Floor.hpp"
#include "../game/Rooms/Rooms.hpp"

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <cmath>
#include <cstdio>

int playerSpeed = 48;
int playerSize = 16;
int playerSpawnX = 16;
int playerSpawnY = 16;
int playerHealth = 100;

const int soundThreshold = 2000;

// Convert joystick raw -> -1/0/+1 using a deadzone around center
static int axisToDir(int raw, int center, int deadzone)
{
    int v = raw - center;
    if (v > deadzone)  return  1;
    if (v < -deadzone) return -1;
    return 0;
}

static void joystickToAim(int rawX, int rawY, int centerX, int centerY, int deadzone, float& outX, float& outY) 
{
    float x = (float)(rawX - centerX);
    float y = (float)(rawY - centerY);

    // deadzone
    if (fabsf(x) < deadzone) x = 0.0f;
    if (fabsf(y) < deadzone) y = 0.0f;

    float len = sqrtf(x * x + y * y);
    if (len < 1e-3f) {
        outX = 0.0f;
        outY = 0.0f;
        return;
    }

    outX = x / len;
    outY = y / len;
}

static void checkDoorUnderPlayer(Player& player, Floor& floor)
{
    const auto& tiles = floor.getData();
    if (tiles.empty()) return;

    const int cx = player.x() + player.getWidth()  / 2;
    const int cy = player.y() + player.getHeight() / 2;

    const int tx = cx / Floor::tileSize;
    const int ty = cy / Floor::tileSize;

    if (tx < 0 || ty < 0 ||
        tx >= Floor::floorWidthInTiles ||
        ty >= Floor::floorHeightInTiles)
        return;

    const int t = tiles[ty * Floor::floorWidthInTiles + tx];
    if (t >= 10 && t <= 13) {
        floor.switchRoomByDoor(player, t);
    }
}

static void drawHUD(Ili9341Display& display, const Player& player,
                    uint16_t textColor)
{ 
    char buf[32];
    std::snprintf(buf, sizeof(buf),
                  "Points:%d HP:%d",
                  player.getPoints(),
                  player.getHealth());

    display.drawText(2, 0, buf, textColor);
}


extern "C" void app_main(void)
{
    // Input 
    InputHardware input;
    esp_err_t e = input.init();
    if (e != ESP_OK) {
        printf("InputHardware init failed: %s\n", esp_err_to_name(e));
        return;
    }

    // Calibrate joystick1 center (average some samples)
    int32_t sumX = 0;
    int32_t sumY = 0;
    const int samples = 20;

    for (int i = 0; i < samples; ++i) {
        input.update();
        sumX += input.getJoystick1x();
        sumY += input.getJoystick1y();
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    const int16_t centerX = (int16_t)(sumX / samples);
    const int16_t centerY = (int16_t)(sumY / samples);

    // Tune this: bigger = less sensitive, smaller = more sensitive
    const int16_t deadzone = 1200;

    // ---- Display ----
    Ili9341Display display(13, 14, 15, 2, -1, 27);
    display.init();

    // ---- Game state ----
    Floor floor("Dungeon 1");
    floor.initRooms(buildRooms());

    Player player(playerSpawnX, playerSpawnY, playerSize, playerSize, playerSpeed, playerHealth);

    // ---- Temp Colors ----
    uint16_t bgColor     = display.rbg565(255,255,255);
    uint16_t wallColor   = display.rbg565(50,50,50);
    uint16_t playerColor = display.rbg565(0,0,0);
    uint16_t gunColor    = display.rbg565(255,180,80);
    uint16_t bulletColor = display.rbg565(0, 0, 0);

    // ---- Timing ----
    const TickType_t frameTicks = pdMS_TO_TICKS(16);
    TickType_t lastWakeTime = xTaskGetTickCount();

    int64_t lastUs = esp_timer_get_time();

    while (true) {
        vTaskDelayUntil(&lastWakeTime, frameTicks);

        // fps checker (unchanged)
        static int frames = 0;
        static int64_t fpslastUs = esp_timer_get_time();
        frames++;
        int64_t fpsnowUs = esp_timer_get_time();
        if (fpsnowUs - fpslastUs >= 1'000'000) {
            ESP_LOGI("FPS", "fps=%d", frames);
            frames = 0;
            fpslastUs = fpsnowUs;
        }

        int64_t nowUs = esp_timer_get_time();
        float dt = (nowUs - lastUs) / 1'000'000.0f;
        lastUs = nowUs;

        // Read joystick 
        input.update();

        // joystick 1
        // screen is inverted so x and y are swapped in here 
        int moveY = axisToDir(input.getJoystick1y(), centerY, deadzone); // up/down
        int moveX = axisToDir(input.getJoystick1x(), centerX, deadzone); // left/right

        // joystick 2
        // aiming 
        float aimX, aimY;
        joystickToAim(input.getJoystick2x(), input.getJoystick2y(),
                    centerX, centerY,
                    1200,
                    aimX, aimY);

        static float lastAimX = 1.0f, lastAimY = 0.0f;
        if (aimX != 0.0f || aimY != 0.0f) {
            lastAimX = aimX;
            lastAimY = aimY;
        }

        // soundsensor
        int soundLevel = input.getSoundSensor();
        if (soundLevel > soundThreshold) {
            player.shoot(floor);
        }


        // again screen is inverted so x and y are swapped in here 
        checkDoorUnderPlayer(player, floor);

        // update
        player.setAim(lastAimY, lastAimX);
        player.move(moveX, moveY, dt, floor);
        
        floor.updateEnemies(player, dt);
        floor.updateBullets(dt);  
        floor.handleBulletEnemyCollisions(player);
        floor.handlePlayerEnemyCollisions(player, dt);  

        // Check if player is dead
        // and "freeze the game"
        if (player.getHealth() <= 0) {
            display.fillScreen(0);

            char buf[32];
            std::snprintf(buf, sizeof(buf),
                        "You Died, Points: %d",
                        player.getPoints());

            display.drawText(100 , 80, buf, bgColor);
            display.present();

            while (true) {
                vTaskDelay(pdMS_TO_TICKS(1000));
            }
        }



        // Draw 
        display.fillScreen(bgColor);
        floor.draw(display, wallColor);
        floor.drawBullets(display, bulletColor);  
        player.drawPlayer(display, playerColor, gunColor);

        drawHUD(display, player, playerColor);

        // push to screen
        display.present();
    }
}
