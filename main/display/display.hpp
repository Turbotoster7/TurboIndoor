#include "esp_err.h"
#include "hub75.h"
#include <new>
#include <cstdint>

    struct Color
    {
        uint8_t r;
        uint8_t g;
        uint8_t b;
    };

    struct Diode
    {
        uint16_t x;
        uint16_t y;
        Color color;
    };

class Display
{
    private:
        uint8_t panels_x;
        uint8_t panels_y;
        uint16_t width;
        uint16_t height;
        uint8_t buffer = CONFIG_HUB75_BIT_DEPTH;
        uint8_t brightness;
        Hub75Driver* matrix = nullptr;
        Hub75Config config{};
        const char* diodeTag = "[Matrix]";

        void createConfig();
        esp_err_t initMatrix(uint8_t brightness);
        void reserveBuffer();
        esp_err_t parseDiode(const Diode& diode);

    public:
        esp_err_t init(uint8_t brightness, uint8_t panels_x, uint8_t panels_y);
        bool      set_brightness(uint8_t level);
        esp_err_t checkBuffer();
        bool set_brightness(uint8_t level);


};

extern Display display;
