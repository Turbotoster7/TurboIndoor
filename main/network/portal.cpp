#include "portal.hpp"
#include "esp_check.h"
#include "esp_log.h"
#include "cJSON.h"
#include "device/memory.hpp"
extern const char index_html_start[] asm("_binary_index_html_start");
extern const char index_html_end[]   asm("_binary_index_html_end");

Portal portal(wifi);

std::string Portal::getMemoryLayout()
{
    return memory.getLayoutFS();
}

esp_err_t Portal::init()
{
    esp_timer_create_args_t args = {};
    args.callback = &Portal::onTimer;
    args.arg = this;
    args.name = "ap_timeout";
    ESP_RETURN_ON_ERROR(esp_timer_create(&args, &apTimer), TAG, "timer create failed");
    if (!start_webserver()) {ESP_LOGE(TAG, "Failed to start webserver");}
    return openAP();
}

esp_err_t Portal::openAP()
{
    ESP_RETURN_ON_ERROR(wifiDriver.startAP(), TAG, "AP start failed");
    esp_timer_stop(apTimer);                              // gdy już tykał, licz od nowa
    return esp_timer_start_once(apTimer, apTimeoutUs);
}

httpd_uri_t Portal::getMain() {
    httpd_uri_t uri_cfg = {}; 
    uri_cfg.uri      = "/";
    uri_cfg.method   = HTTP_GET;
    uri_cfg.handler  = &Portal::getMain_handler;
    uri_cfg.user_ctx = this;
    return uri_cfg;
}

httpd_uri_t Portal::getWifiStatus()
{
    httpd_uri_t uri_cfg = {};
    uri_cfg.uri         = "/api/wifi/status";
    uri_cfg.method      = HTTP_GET;
    uri_cfg.handler     = &Portal::getWifiStatus_handler;
    uri_cfg.user_ctx    = this;
    return uri_cfg;
}

httpd_uri_t Portal::getLayout()
{
    httpd_uri_t uri_cfg = {};
    uri_cfg.uri         = "/api/layout";
    uri_cfg.method      = HTTP_GET;
    uri_cfg.handler     = &Portal::getLayout_handler;
    uri_cfg.user_ctx    = this;
    return uri_cfg;
}

esp_err_t Portal::getLayout_handler(httpd_req_t* req)
{
    auto* instance = static_cast<Portal*>(req->user_ctx);
    if (instance == nullptr) return ESP_FAIL;
    auto str = instance->getMemoryLayout();
    if (str.empty()) return httpd_resp_send_404(req);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, str.c_str(), HTTPD_RESP_USE_STRLEN);
}


esp_err_t Portal::getWifiStatus_handler(httpd_req_t* req)
{
    auto* instace = static_cast<Portal*>(req->user_ctx);
    if (instace == nullptr) return ESP_FAIL;
    cJSON* json = cJSON_CreateObject();
    cJSON_AddBoolToObject(json, "connected", instace->wifiDriver.testConnection());
    auto ssid = instace->wifiDriver.getSSID();
    const char* toJson = ssid.c_str();
    cJSON_AddStringToObject(json, "ssid", toJson);
    char *json_str = cJSON_PrintUnformatted(json);
    if (json_str == nullptr)
    {
        cJSON_Delete(json);
        return httpd_resp_send_500(req);
    }
    httpd_resp_set_type(req, "application/json");
    esp_err_t res = httpd_resp_send(req, json_str, HTTPD_RESP_USE_STRLEN);
    cJSON_free(json_str);
    cJSON_Delete(json);
    return res;
}


esp_err_t Portal::getMain_handler(httpd_req_t* req) {
    auto* instance = static_cast<Portal*>(req->user_ctx);
    if (instance == nullptr) {
        return ESP_FAIL;
    }
    const size_t html_Size = (index_html_end - index_html_start - 1);
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, index_html_start, html_Size);
}

bool Portal::start_webserver() {
    if (webserver != nullptr) {
        // Serwer is already working
        return false;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.core_id = 0;
    config.stack_size = 6144;
    
    if (httpd_start(&webserver, &config) != ESP_OK) {
        return false;
    }
    httpd_uri_t sites[] = { getMain(), getWifiStatus(), getLayout() };

    for (auto& site : sites)
    {
        if (httpd_register_uri_handler(webserver, &site) != ESP_OK) {
            httpd_stop(webserver);
            webserver = nullptr;
            return false;
        }
    }
    return true;
}

void Portal::onTimer(void* arg)
{
    static_cast<Portal*>(arg)->tryShutdown();
}

void Portal::tryShutdown()
{
    if (wifiDriver.apClients() > 0 || !wifiDriver.testConnection())
    {
        esp_timer_start_once(apTimer, recheckUs);         // jeszcze potrzebny, sprawdź za 30 s
        return;
    }
    wifiDriver.stopAP();
}