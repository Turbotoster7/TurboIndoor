#include "console.hpp"
#include <cinttypes>
#include <cstdio>
#include <ctime>
#include <sys/time.h>
#include "argtable3/argtable3.h"
#include "esp_app_desc.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_idf_version.h"
#include "esp_mac.h"
#include "esp_rom_sys.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "device/memory.hpp"

static const char* resetReasonToString(esp_reset_reason_t reason)
{
    switch (reason)
    {
        case ESP_RST_POWERON:   return "Power-on";
        case ESP_RST_EXT:       return "External pin";
        case ESP_RST_SW:        return "Software reset via esp_restart";
        case ESP_RST_PANIC:     return "Exception/panic";
        case ESP_RST_INT_WDT:   return "Interrupt watchdog";
        case ESP_RST_TASK_WDT:  return "Task watchdog";
        case ESP_RST_WDT:       return "Other watchdog";
        case ESP_RST_DEEPSLEEP: return "Wake up from deep sleep";
        case ESP_RST_BROWNOUT:  return "Brownout";
        case ESP_RST_SDIO:      return "SDIO";
        default:                return "Unknown";
    }
}

static int cmdSysinfo(int argc, char** argv, std::string& reply)
{
    const esp_app_desc_t* app = esp_app_get_description();
    appendf(reply, "Project: %s %s\n", app->project_name, app->version);
    appendf(reply, "ESP-IDF version: %s\n", esp_get_idf_version());
    appendf(reply, "Compiled: %s %s\n", app->date, app->time);

    esp_chip_info_t info;
    esp_chip_info(&info);
    reply += "\nChip info:\n";
    appendf(reply, "\tModel: %s\n", CONFIG_IDF_TARGET);
    appendf(reply, "\tRevision: v%d.%d\n", info.revision / 100, info.revision % 100);
    appendf(reply, "\tCores: %d\n", info.cores);
    appendf(reply, "\tClock: %" PRIu32 " MHz\n", esp_rom_get_cpu_ticks_per_us());
    appendf(reply, "\tFeatures:%s%s%s%s%s\n",
            info.features & CHIP_FEATURE_WIFI_BGN ? " 802.11bgn" : "",
            info.features & CHIP_FEATURE_BLE ? " BLE" : "",
            info.features & CHIP_FEATURE_BT ? " BT" : "",
            info.features & CHIP_FEATURE_EMB_FLASH ? " Embedded-Flash" : " External-Flash",
            info.features & CHIP_FEATURE_EMB_PSRAM ? " Embedded-PSRAM" : "");

    uint8_t mac[6];
    esp_efuse_mac_get_default(mac);
    appendf(reply, "EFuse MAC: " MACSTR "\n", MAC2STR(mac));

    uint32_t flash_size = 0;
    esp_flash_get_size(nullptr, &flash_size);
    appendf(reply, "Flash size: %" PRIu32 " MB\n", flash_size / (1024 * 1024));
    appendf(reply, "PSRAM size: %u MB\n", heap_caps_get_total_size(MALLOC_CAP_SPIRAM) / (1024 * 1024));

    appendf(reply, "\nReset reason: %s\n", resetReasonToString(esp_reset_reason()));
    appendf(reply, "Uptime: %lld s", esp_timer_get_time() / 1000000);
    return 0;
}

static void restartNow(void* arg)
{
    esp_restart();
}

static int cmdRestart(int argc, char** argv, std::string& reply)
{
    esp_timer_create_args_t timer_args = {};
    timer_args.callback = &restartNow;
    timer_args.name = "restart";
    esp_timer_handle_t timer;
    if (esp_timer_create(&timer_args, &timer) != ESP_OK || esp_timer_start_once(timer, 1000 * 1000) != ESP_OK)
    {
        reply = "Could not schedule the restart";
        return 1;
    }
    reply = "Restarting in 1 s...";
    return 0;
}

static int cmdMeminfo(int argc, char** argv, std::string& reply)
{
    size_t free = heap_caps_get_free_size(MALLOC_CAP_DEFAULT) / 1024;
    size_t total = heap_caps_get_total_size(MALLOC_CAP_DEFAULT) / 1024;
    size_t min = heap_caps_get_minimum_free_size(MALLOC_CAP_DEFAULT) / 1024;

    appendf(reply, "Heap: %u KB free, %u KB used, (%u KB total)\n", free, total - free, total);
    appendf(reply, "Minimum free heap size during uptime was: %u KB", min);
    return 0;
}

static struct
{
    arg_str* set;
    arg_str* format;
    struct arg_end* end; // "struct" needed, arg_end is also a function
} dateArgs;

int setLocation(int argc, char** argv, std::string& reply)
{

    if (argc < 3)
    {
        reply = "Invalid format - check /setLocation lat long";
        return 1;
    }
    float longitude {};
    float latitude {};
    // atoi because I want default as 0, front would parse ,
    longitude = strtof(argv[2], nullptr);
    latitude = strtof(argv[1], nullptr);
    if (!memory.saveLoaction({latitude, longitude}))
    {
        reply = "Saving failed";
        return 1;
    }
    
    reply = "przyszlo " + std::to_string(latitude) + ", " + std::to_string(longitude);
    return 0;
}

static int cmdDate(int argc, char** argv, std::string& reply)
{
    if (arg_parse(argc, argv, reinterpret_cast<void**>(&dateArgs)) != 0)
    {
        // Same as arg_print_errors(), but into a string instead of stderr
        arg_dstr_t errors = arg_dstr_create();
        arg_print_errors_ds(errors, dateArgs.end, argv[0]);
        reply = arg_dstr_cstr(errors);
        arg_dstr_destroy(errors);
        return 1;
    }

    tzset();
    char buffer[100];

    if (dateArgs.set->count > 0)
    {
        tm t = {};
        if (!strptime(dateArgs.set->sval[0], "%Y-%m-%d %H:%M:%S", &t))
        {
            reply = "Expected datetime in format 'YYYY-MM-DD HH:MM:SS' (e.g. date -s \"2026-10-14 22:47:00\")";
            return 1;
        }

        timeval tv = {};
        tv.tv_sec = mktime(&t);
        if (settimeofday(&tv, nullptr) != 0)
        {
            reply = "Could not set system time";
            return 1;
        }

        time_t now = time(nullptr);
        strftime(buffer, sizeof(buffer), "%a %b %e %H:%M:%S %Z %Y", localtime(&now));
        appendf(reply, "Time set: %s", buffer);
        return 0;
    }

    const char* format = "%a %b %e %H:%M:%S %Z %Y";
    if (dateArgs.format->count > 0)
    {
        format = dateArgs.format->sval[0];
        if (format[0] != '+')
        {
            reply = "Format string must start with an +!";
            return 1;
        }
        format++;
    }

    time_t now = time(nullptr);
    strftime(buffer, sizeof(buffer), format, localtime(&now));
    reply = buffer;
    return 0;
}

static int cmdClear(int argc, char** argv, std::string& reply)
{
    // ANSI codes only mean something to a terminal, so this goes straight to the console
    // and leaves the reply empty (over MQTT the command does nothing useful)
    printf("\033[2J\033[H");
    return 0;
}

void registerSystemCommands()
{
    dateArgs.set = arg_str0("s", "set", "<datetime>", "Set time, format 'YYYY-MM-DD HH:MM:SS'");
    dateArgs.format = arg_str0(nullptr, nullptr, "+<format>", "strftime output format");
    dateArgs.end = arg_end(2);

    registerCommand("/sysinfo", &cmdSysinfo, "Shows informations about the system like chip model and ESP-IDF version");
    registerCommand("/restart", &cmdRestart, "Restart / Reboot the system");
    registerCommand("/meminfo", &cmdMeminfo, "Shows information about heap usage");
    registerCommand("/date", &cmdDate, "Shows and modify the system time", nullptr, &dateArgs);
    registerCommand("/clear", &cmdClear, "Clears the screen using ANSI codes");
    registerCommand("/setLocation", &setLocation, "Sets the location of the measurements");
}
