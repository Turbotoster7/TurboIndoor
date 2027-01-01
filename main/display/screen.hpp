#pragma once
#include "display.hpp"
#include "parseLayout/layout.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

class Screen
{
    private:
        static constexpr uint32_t frameMs{30};
        static constexpr const char* TAG = "[SCREEN]";
        static void taskWrapper(void* pvParameters);
        void loop();                                  // task: rysuje w kółko
        TaskHandle_t starter = nullptr;     // app_main, waits in init() for the first layout
        TaskHandle_t taskHandler = nullptr;
        Display& display;                             // pożyczony, żyje osobno
        Layout layout{};                              // własny, tu mieszkają bloki
    public:
        explicit Screen(Display& display) : display(display) {}
        esp_err_t init();     
        void layoutChanged();                        // startuje task



    };

extern Screen screen;