#include "console.hpp"
#include <cinttypes>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>
#include "argtable3/argtable3.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "lwip/inet.h"
#include "lwip/netdb.h"
#include "ping/ping_sock.h"

static const char* wifiModeToString(wifi_mode_t mode)
{
    switch (mode)
    {
        case WIFI_MODE_NULL:  return "Not initialized";
        case WIFI_MODE_AP:    return "Accesspoint";
        case WIFI_MODE_STA:   return "Station";
        case WIFI_MODE_APSTA: return "Station + Accesspoint";
        default:              return "Unknown";
    }
}

static struct
{
    arg_int* count;
    arg_str* host;
    struct arg_end* end; // "struct" needed, arg_end is also a function
} pingArgs;

static void onPingSuccess(esp_ping_handle_t hdl, void* args)
{
    uint8_t ttl;
    uint16_t seqno;
    uint32_t elapsed_time, recv_len;
    ip_addr_t target_addr;
    esp_ping_get_profile(hdl, ESP_PING_PROF_SEQNO, &seqno, sizeof(seqno));
    esp_ping_get_profile(hdl, ESP_PING_PROF_TTL, &ttl, sizeof(ttl));
    esp_ping_get_profile(hdl, ESP_PING_PROF_IPADDR, &target_addr, sizeof(target_addr));
    esp_ping_get_profile(hdl, ESP_PING_PROF_SIZE, &recv_len, sizeof(recv_len));
    esp_ping_get_profile(hdl, ESP_PING_PROF_TIMEGAP, &elapsed_time, sizeof(elapsed_time));
    printf("%" PRIu32 " bytes from %s icmp_seq=%u ttl=%u time=%" PRIu32 " ms\n",
           recv_len, ipaddr_ntoa(&target_addr), seqno, ttl, elapsed_time);
}

static void onPingTimeout(esp_ping_handle_t hdl, void* args)
{
    uint16_t seqno;
    ip_addr_t target_addr;
    esp_ping_get_profile(hdl, ESP_PING_PROF_SEQNO, &seqno, sizeof(seqno));
    esp_ping_get_profile(hdl, ESP_PING_PROF_IPADDR, &target_addr, sizeof(target_addr));
    printf("From %s icmp_seq=%u timeout\n", ipaddr_ntoa(&target_addr), seqno);
}

static void onPingEnd(esp_ping_handle_t hdl, void* args)
{
    xSemaphoreGive(static_cast<SemaphoreHandle_t>(args));
}

static int cmdPing(int argc, char** argv)
{
    if (arg_parse(argc, argv, reinterpret_cast<void**>(&pingArgs)) != 0)
    {
        arg_print_errors(stderr, pingArgs.end, argv[0]);
        return 1;
    }

    const char* hostname = pingArgs.host->sval[0];
    uint32_t count = pingArgs.count->count > 0 ? pingArgs.count->ival[0] : 5;

    addrinfo hint = {};
    hint.ai_family = AF_INET;
    addrinfo* res = nullptr;
    int result = getaddrinfo(hostname, nullptr, &hint, &res);
    if (result != 0 || !res)
    {
        fprintf(stderr, "Could not resolve hostname! (getaddrinfo returned %d)\n", result);
        return 1;
    }

    ip_addr_t target_addr = {};
    in_addr addr4 = reinterpret_cast<sockaddr_in*>(res->ai_addr)->sin_addr;
    inet_addr_to_ip4addr(ip_2_ip4(&target_addr), &addr4);
    freeaddrinfo(res);

    SemaphoreHandle_t done = xSemaphoreCreateBinary();
    if (!done)
    {
        return 1;
    }

    esp_ping_config_t config = ESP_PING_DEFAULT_CONFIG();
    config.target_addr = target_addr;
    config.count = count; // 0 means infinite
    config.task_stack_size = 4096;

    esp_ping_callbacks_t cbs = {};
    cbs.on_ping_success = onPingSuccess;
    cbs.on_ping_timeout = onPingTimeout;
    cbs.on_ping_end = onPingEnd;
    cbs.cb_args = done;

    esp_ping_handle_t ping;
    if (esp_ping_new_session(&config, &cbs, &ping) != ESP_OK)
    {
        fprintf(stderr, "Could not create ping session\n");
        vSemaphoreDelete(done);
        return 1;
    }
    esp_ping_start(ping);

    // Make stdin non blocking so Ctrl+C / Ctrl+D can abort while we wait for the session to end
    int flags = fcntl(fileno(stdin), F_GETFL, 0);
    fcntl(fileno(stdin), F_SETFL, flags | O_NONBLOCK);
    while (xSemaphoreTake(done, pdMS_TO_TICKS(50)) != pdTRUE)
    {
        char c;
        if (read(fileno(stdin), &c, 1) == 1 && (c == 3 || c == 4))
        {
            esp_ping_stop(ping);
            xSemaphoreTake(done, portMAX_DELAY); // on_ping_end still fires after stop
            break;
        }
    }
    // Restore flags, otherwise linenoise breaks when it takes over again
    fcntl(fileno(stdin), F_SETFL, flags);

    uint32_t transmitted;
    uint32_t received;
    uint32_t total_time_ms;
    esp_ping_get_profile(ping, ESP_PING_PROF_REQUEST, &transmitted, sizeof(transmitted));
    esp_ping_get_profile(ping, ESP_PING_PROF_REPLY, &received, sizeof(received));
    esp_ping_get_profile(ping, ESP_PING_PROF_DURATION, &total_time_ms, sizeof(total_time_ms));
    printf("%" PRIu32 " packets transmitted, %" PRIu32 " received, time %" PRIu32 " ms\n", transmitted, received, total_time_ms);

    // The ping task frees the session itself and won't call on_ping_end again, so the semaphore can go now
    esp_ping_delete_session(ping);
    vSemaphoreDelete(done);
    return 0;
}

static int cmdIpconfig(int argc, char** argv)
{
    printf("==== WLAN ====\n");

    wifi_mode_t mode;
    if (esp_wifi_get_mode(&mode) != ESP_OK)
    {
        printf("Mode: %s\n", wifiModeToString(WIFI_MODE_NULL));
        return 0;
    }
    printf("Mode: %s\n", wifiModeToString(mode));

    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) != ESP_OK)
    {
        printf("Status: Disconnected\n");
        return 0;
    }
    printf("Status: Connected\n");

    printf("\n");
    printf("SSID: %s\n", reinterpret_cast<const char*>(ap.ssid));
    printf("BSSID: " MACSTR "\n", MAC2STR(ap.bssid));
    printf("Channel: %u\n", ap.primary);
    printf("RSSI: %d dBm\n", ap.rssi);

    esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (!netif)
    {
        return 0;
    }

    esp_netif_ip_info_t ip;
    if (esp_netif_get_ip_info(netif, &ip) == ESP_OK)
    {
        printf("\n");
        printf("IP: " IPSTR "\n", IP2STR(&ip.ip));
        printf("Subnet Mask: " IPSTR "\n", IP2STR(&ip.netmask));
        printf("Gateway: " IPSTR "\n", IP2STR(&ip.gw));
    }

    printf("\n");
    const char* hostname = nullptr;
    if (esp_netif_get_hostname(netif, &hostname) == ESP_OK && hostname)
    {
        printf("Hostname: %s\n", hostname);
    }

    esp_netif_dns_info_t dns;
    if (esp_netif_get_dns_info(netif, ESP_NETIF_DNS_MAIN, &dns) == ESP_OK)
    {
        printf("DNS1: " IPSTR "\n", IP2STR(&dns.ip.u_addr.ip4));
    }
    if (esp_netif_get_dns_info(netif, ESP_NETIF_DNS_BACKUP, &dns) == ESP_OK)
    {
        printf("DNS2: " IPSTR "\n", IP2STR(&dns.ip.u_addr.ip4));
    }
    return 0;
}

void registerNetworkCommands()
{
    pingArgs.count = arg_int0("n", "count", "<n>", "Number of pings, 0 means infinite (default 5). Abort with Ctrl+C");
    pingArgs.host = arg_str1(nullptr, nullptr, "<host>", "Hostname or IPv4 address");
    pingArgs.end = arg_end(2);

    registerCommand("ping", &cmdPing, "Ping host", nullptr, &pingArgs);
    registerCommand("ipconfig", &cmdIpconfig, "Show IP and connection informations");
}
