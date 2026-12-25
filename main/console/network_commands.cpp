#include "console.hpp"
#include <cinttypes>
#include <cstdio>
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

// Passed to the ping callbacks through cb_args
struct PingContext
{
    SemaphoreHandle_t done;
    std::string* reply; // the ping task appends here, cmdPing reads it only after "done"
};

static void onPingSuccess(esp_ping_handle_t hdl, void* args)
{
    auto* ctx = static_cast<PingContext*>(args);
    uint8_t ttl;
    uint16_t seqno;
    uint32_t elapsed_time, recv_len;
    ip_addr_t target_addr;
    esp_ping_get_profile(hdl, ESP_PING_PROF_SEQNO, &seqno, sizeof(seqno));
    esp_ping_get_profile(hdl, ESP_PING_PROF_TTL, &ttl, sizeof(ttl));
    esp_ping_get_profile(hdl, ESP_PING_PROF_IPADDR, &target_addr, sizeof(target_addr));
    esp_ping_get_profile(hdl, ESP_PING_PROF_SIZE, &recv_len, sizeof(recv_len));
    esp_ping_get_profile(hdl, ESP_PING_PROF_TIMEGAP, &elapsed_time, sizeof(elapsed_time));
    appendf(*ctx->reply, "%" PRIu32 " bytes from %s icmp_seq=%u ttl=%u time=%" PRIu32 " ms\n",
            recv_len, ipaddr_ntoa(&target_addr), seqno, ttl, elapsed_time);
}

static void onPingTimeout(esp_ping_handle_t hdl, void* args)
{
    auto* ctx = static_cast<PingContext*>(args);
    uint16_t seqno;
    ip_addr_t target_addr;
    esp_ping_get_profile(hdl, ESP_PING_PROF_SEQNO, &seqno, sizeof(seqno));
    esp_ping_get_profile(hdl, ESP_PING_PROF_IPADDR, &target_addr, sizeof(target_addr));
    appendf(*ctx->reply, "From %s icmp_seq=%u timeout\n", ipaddr_ntoa(&target_addr), seqno);
}

static void onPingEnd(esp_ping_handle_t hdl, void* args)
{
    xSemaphoreGive(static_cast<PingContext*>(args)->done);
}

static int cmdPing(int argc, char** argv, std::string& reply)
{
    if (arg_parse(argc, argv, reinterpret_cast<void**>(&pingArgs)) != 0)
    {
        // Same as arg_print_errors(), but into a string instead of stderr
        arg_dstr_t errors = arg_dstr_create();
        arg_print_errors_ds(errors, pingArgs.end, argv[0]);
        reply = arg_dstr_cstr(errors);
        arg_dstr_destroy(errors);
        return 1;
    }

    const char* hostname = pingArgs.host->sval[0];
    int count = pingArgs.count->count > 0 ? pingArgs.count->ival[0] : 5;
    // The reply is sent only when the command ends, so an infinite ping would never answer
    if (count < 1 || count > 20)
    {
        reply = "Count must be between 1 and 20";
        return 1;
    }

    addrinfo hint = {};
    hint.ai_family = AF_INET;
    addrinfo* res = nullptr;
    int result = getaddrinfo(hostname, nullptr, &hint, &res);
    if (result != 0 || !res)
    {
        appendf(reply, "Could not resolve hostname! (getaddrinfo returned %d)", result);
        return 1;
    }

    ip_addr_t target_addr = {};
    in_addr addr4 = reinterpret_cast<sockaddr_in*>(res->ai_addr)->sin_addr;
    inet_addr_to_ip4addr(ip_2_ip4(&target_addr), &addr4);
    freeaddrinfo(res);

    PingContext ctx = {};
    ctx.done = xSemaphoreCreateBinary();
    ctx.reply = &reply;
    if (!ctx.done)
    {
        reply = "Out of memory";
        return 1;
    }

    esp_ping_config_t config = ESP_PING_DEFAULT_CONFIG();
    config.target_addr = target_addr;
    config.count = count;
    config.task_stack_size = 4096;

    esp_ping_callbacks_t cbs = {};
    cbs.on_ping_success = onPingSuccess;
    cbs.on_ping_timeout = onPingTimeout;
    cbs.on_ping_end = onPingEnd;
    cbs.cb_args = &ctx;

    esp_ping_handle_t ping;
    if (esp_ping_new_session(&config, &cbs, &ping) != ESP_OK)
    {
        reply = "Could not create ping session";
        vSemaphoreDelete(ctx.done);
        return 1;
    }
    appendf(reply, "PING %s (%s)\n", hostname, ipaddr_ntoa(&target_addr));
    esp_ping_start(ping);
    // No Ctrl+C anymore: the command may run from MQTT, where reading stdin would steal the console's input
    xSemaphoreTake(ctx.done, portMAX_DELAY);

    uint32_t transmitted;
    uint32_t received;
    uint32_t total_time_ms;
    esp_ping_get_profile(ping, ESP_PING_PROF_REQUEST, &transmitted, sizeof(transmitted));
    esp_ping_get_profile(ping, ESP_PING_PROF_REPLY, &received, sizeof(received));
    esp_ping_get_profile(ping, ESP_PING_PROF_DURATION, &total_time_ms, sizeof(total_time_ms));
    appendf(reply, "%" PRIu32 " packets transmitted, %" PRIu32 " received, time %" PRIu32 " ms", transmitted, received, total_time_ms);

    // The ping task frees the session itself and won't call on_ping_end again, so the semaphore can go now
    esp_ping_delete_session(ping);
    vSemaphoreDelete(ctx.done);
    return 0;
}

static int cmdIpconfig(int argc, char** argv, std::string& reply)
{
    reply += "==== WLAN ====\n";

    wifi_mode_t mode;
    if (esp_wifi_get_mode(&mode) != ESP_OK)
    {
        appendf(reply, "Mode: %s\n", wifiModeToString(WIFI_MODE_NULL));
        return 0;
    }
    appendf(reply, "Mode: %s\n", wifiModeToString(mode));

    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) != ESP_OK)
    {
        reply += "Status: Disconnected\n";
        return 0;
    }
    reply += "Status: Connected\n";

    reply += "\n";
    appendf(reply, "SSID: %s\n", reinterpret_cast<const char*>(ap.ssid));
    appendf(reply, "BSSID: " MACSTR "\n", MAC2STR(ap.bssid));
    appendf(reply, "Channel: %u\n", ap.primary);
    appendf(reply, "RSSI: %d dBm\n", ap.rssi);

    esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (!netif)
    {
        return 0;
    }

    esp_netif_ip_info_t ip;
    if (esp_netif_get_ip_info(netif, &ip) == ESP_OK)
    {
        reply += "\n";
        appendf(reply, "IP: " IPSTR "\n", IP2STR(&ip.ip));
        appendf(reply, "Subnet Mask: " IPSTR "\n", IP2STR(&ip.netmask));
        appendf(reply, "Gateway: " IPSTR "\n", IP2STR(&ip.gw));
    }

    reply += "\n";
    const char* hostname = nullptr;
    if (esp_netif_get_hostname(netif, &hostname) == ESP_OK && hostname)
    {
        appendf(reply, "Hostname: %s\n", hostname);
    }

    esp_netif_dns_info_t dns;
    if (esp_netif_get_dns_info(netif, ESP_NETIF_DNS_MAIN, &dns) == ESP_OK)
    {
        appendf(reply, "DNS1: " IPSTR "\n", IP2STR(&dns.ip.u_addr.ip4));
    }
    if (esp_netif_get_dns_info(netif, ESP_NETIF_DNS_BACKUP, &dns) == ESP_OK)
    {
        appendf(reply, "DNS2: " IPSTR "\n", IP2STR(&dns.ip.u_addr.ip4));
    }
    return 0;
}

void registerNetworkCommands()
{
    pingArgs.count = arg_int0("n", "count", "<n>", "Number of pings, 1-20 (default 5)");
    pingArgs.host = arg_str1(nullptr, nullptr, "<host>", "Hostname or IPv4 address");
    pingArgs.end = arg_end(2);

    registerCommand("/ping", &cmdPing, "Ping host", nullptr, &pingArgs);
    registerCommand("/ipconfig", &cmdIpconfig, "Show IP and connection informations");
}
