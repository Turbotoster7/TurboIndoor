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

static int cmdSysinfo(int argc, char** argv)
{
    const esp_app_desc_t* app = esp_app_get_description();
    printf("Project: %s %s\n", app->project_name, app->version);
    printf("ESP-IDF version: %s\n", esp_get_idf_version());
    printf("Compiled: %s %s\n", app->date, app->time);

    esp_chip_info_t info;
    esp_chip_info(&info);
    printf("\nChip info:\n");
    printf("\tModel: %s\n", CONFIG_IDF_TARGET);
    printf("\tRevision: v%d.%d\n", info.revision / 100, info.revision % 100);
    printf("\tCores: %d\n", info.cores);
    printf("\tClock: %" PRIu32 " MHz\n", esp_rom_get_cpu_ticks_per_us());
    printf("\tFeatures:%s%s%s%s%s\n",
           info.features & CHIP_FEATURE_WIFI_BGN ? " 802.11bgn" : "",
           info.features & CHIP_FEATURE_BLE ? " BLE" : "",
           info.features & CHIP_FEATURE_BT ? " BT" : "",
           info.features & CHIP_FEATURE_EMB_FLASH ? " Embedded-Flash" : " External-Flash",
           info.features & CHIP_FEATURE_EMB_PSRAM ? " Embedded-PSRAM" : "");

    uint8_t mac[6];
    esp_efuse_mac_get_default(mac);
    printf("EFuse MAC: " MACSTR "\n", MAC2STR(mac));

    uint32_t flash_size = 0;
    esp_flash_get_size(nullptr, &flash_size);
    printf("Flash size: %" PRIu32 " MB\n", flash_size / (1024 * 1024));
    printf("PSRAM size: %u MB\n", heap_caps_get_total_size(MALLOC_CAP_SPIRAM) / (1024 * 1024));

    printf("\nReset reason: %s\n", resetReasonToString(esp_reset_reason()));
    printf("Uptime: %lld s\n", esp_timer_get_time() / 1000000);
    return 0;
}

static int cmdRestart(int argc, char** argv)
{
    printf("Restarting...\n");
    fflush(stdout);
    esp_restart();
    return 0;
}

static int cmdMeminfo(int argc, char** argv)
{
    size_t free = heap_caps_get_free_size(MALLOC_CAP_DEFAULT) / 1024;
    size_t total = heap_caps_get_total_size(MALLOC_CAP_DEFAULT) / 1024;
    size_t min = heap_caps_get_minimum_free_size(MALLOC_CAP_DEFAULT) / 1024;

    printf("Heap: %u KB free, %u KB used, (%u KB total)\n", free, total - free, total);
    printf("Minimum free heap size during uptime was: %u KB\n", min);
    return 0;
}

static struct
{
    arg_str* set;
    arg_str* format;
    struct arg_end* end; // "struct" needed, arg_end is also a function
} dateArgs;

static int cmdDate(int argc, char** argv)
{
    if (arg_parse(argc, argv, reinterpret_cast<void**>(&dateArgs)) != 0)
    {
        arg_print_errors(stderr, dateArgs.end, argv[0]);
        return 1;
    }

    tzset();
    char buffer[100];

    if (dateArgs.set->count > 0)
    {
        tm t = {};
        if (!strptime(dateArgs.set->sval[0], "%Y-%m-%d %H:%M:%S", &t))
        {
            fprintf(stderr, "Expected datetime in format 'YYYY-MM-DD HH:MM:SS' (e.g. date -s \"2026-10-14 22:47:00\")\n");
            return 1;
        }

        timeval tv = {};
        tv.tv_sec = mktime(&t);
        if (settimeofday(&tv, nullptr) != 0)
        {
            fprintf(stderr, "Could not set system time\n");
            return 1;
        }

        time_t now = time(nullptr);
        strftime(buffer, sizeof(buffer), "%a %b %e %H:%M:%S %Z %Y", localtime(&now));
        printf("Time set: %s\n", buffer);
        return 0;
    }

    const char* format = "%a %b %e %H:%M:%S %Z %Y";
    if (dateArgs.format->count > 0)
    {
        format = dateArgs.format->sval[0];
        if (format[0] != '+')
        {
            fprintf(stderr, "Format string must start with an +!\n");
            return 1;
        }
        format++;
    }

    time_t now = time(nullptr);
    strftime(buffer, sizeof(buffer), format, localtime(&now));
    printf("%s\n", buffer);
    return 0;
}

static int cmdClear(int argc, char** argv)
{
    printf("\033[2J\033[H");
    return 0;
}

void registerSystemCommands()
{
    dateArgs.set = arg_str0("s", "set", "<datetime>", "Set time, format 'YYYY-MM-DD HH:MM:SS'");
    dateArgs.format = arg_str0(nullptr, nullptr, "+<format>", "strftime output format");
    dateArgs.end = arg_end(2);

    registerCommand("sysinfo", &cmdSysinfo, "Shows informations about the system like chip model and ESP-IDF version");
    registerCommand("restart", &cmdRestart, "Restart / Reboot the system");
    registerCommand("meminfo", &cmdMeminfo, "Shows information about heap usage");
    registerCommand("date", &cmdDate, "Shows and modify the system time", nullptr, &dateArgs);
    registerCommand("clear", &cmdClear, "Clears the screen using ANSI codes");
}
