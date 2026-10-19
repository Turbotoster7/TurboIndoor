#include "esp_err.h"
#include "hub75.h"
#include <new>
#include <cstdint>

class Display
{
    private:
        uint8_t panels_x;
        uint8_t panels_y;
        uint8_t width;
        uint8_t height;
        uint8_t buffer = CONFIG_HUB75_BIT_DEPTH;
        uint8_t brightness;
        const char* TAG = "display";
        void createConfig();
        void reserveBuffer();

    public:
        esp_err_t init(uint8_t brightness, uint8_t panels_x, uint8_t panels_y);
        bool      set_brightness(uint8_t level);
        esp_err_t checkBuffer();

};