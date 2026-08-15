#include "webui.h"

#include <inttypes.h>
#include <stdio.h>

#include "esp_heap_caps.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "ethernet_manager.h"
#include "ota_manager.h"

#define FIRMWARE_VERSION "0.1.0"

static const char *TAG = "webui";
static httpd_handle_t server;

static const char index_html[] =
    "<!doctype html><html><head><meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>ESP32-P4-ETH</title><style>body{font-family:system-ui;max-width:42rem;margin:2rem auto;padding:0 1rem}"
    "dt{font-weight:600}dd{margin:0 0 1rem}.ok{color:#16803c}.down{color:#a32d2d}</style></head><body>"
    "<h1>ESP32-P4-ETH</h1><h2>Ethernet</h2><dl><dt>Connection</dt><dd id=connected>...</dd>"
    "<dt>IP Address</dt><dd id=ip>...</dd><dt>MAC Address</dt><dd id=mac>...</dd>"
    "<dt>Gateway</dt><dd id=gateway>...</dd><dt>Uptime</dt><dd id=uptime>...</dd>"
    "<dt>Free Heap</dt><dd id=heap>...</dd><dt>Free PSRAM</dt><dd id=psram>...</dd>"
    "<dt>Firmware Version</dt><dd id=version>...</dd></dl><h2>Firmware Update</h2>"
    "<input type=file id=firmware accept=.bin><button onclick=updateFirmware()>Update</button><p id=result></p>"
    "<script>async function status(){let s=await fetch('/api/status');let j=await s.json();"
    "for(let k in j){let e=document.getElementById(k);if(e)e.textContent=j[k]}let e=document.getElementById('connected');"
    "e.className=e.textContent==='Connected'?'ok':'down'}async function updateFirmware(){let f=firmware.files[0];"
    "if(!f)return;result.textContent='Uploading...';let r=await fetch('/api/update',{method:'POST',body:f});result.textContent=await r.text()}"
    "status();setInterval(status,2000)</script></body></html>";

static esp_err_t index_handler(httpd_req_t *request)
{
    httpd_resp_set_type(request, "text/html");
    return httpd_resp_send(request, index_html, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t status_handler(httpd_req_t *request)
{
    esp_netif_ip_info_t ip_info = { 0 };
    uint8_t mac[6] = { 0 };
    char json[384];

    esp_netif_get_ip_info(ethernet_manager_get_netif(), &ip_info);
    ethernet_manager_get_mac(mac);
    snprintf(json, sizeof(json),
             "{\"connected\":\"%s\",\"ip\":\"" IPSTR "\",\"mac\":\"%02x:%02x:%02x:%02x:%02x:%02x\","
             "\"gateway\":\"" IPSTR "\",\"uptime\":\"%" PRIu64 " s\",\"heap\":\"%" PRIu32 " bytes\","
             "\"psram\":\"%" PRIu32 " bytes\",\"version\":\"%s\"}",
             ethernet_manager_is_connected() ? "Connected" : "Disconnected", IP2STR(&ip_info.ip),
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], IP2STR(&ip_info.gw),
             (uint64_t)(esp_timer_get_time() / 1000000), esp_get_free_heap_size(),
             (uint32_t)heap_caps_get_free_size(MALLOC_CAP_SPIRAM), FIRMWARE_VERSION);
    httpd_resp_set_type(request, "application/json");
    return httpd_resp_send(request, json, HTTPD_RESP_USE_STRLEN);
}

static void restart_task(void *arg)
{
    vTaskDelay(pdMS_TO_TICKS(1000));
    esp_restart();
}

static esp_err_t update_handler(httpd_req_t *request)
{
    esp_err_t err = ota_manager_update_from_http(request);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "OTA update failed: %s", esp_err_to_name(err));
        httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Firmware update failed");
        return err;
    }

    httpd_resp_sendstr(request, "Firmware update complete. Rebooting...");
    xTaskCreate(restart_task, "ota_restart", 2048, NULL, 5, NULL);
    return ESP_OK;
}

esp_err_t webui_start(void)
{
    if (server != NULL) {
        return ESP_OK;
    }
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    esp_err_t err = httpd_start(&server, &config);
    if (err != ESP_OK) {
        return err;
    }
    const httpd_uri_t index = { .uri = "/", .method = HTTP_GET, .handler = index_handler };
    const httpd_uri_t status = { .uri = "/api/status", .method = HTTP_GET, .handler = status_handler };
    const httpd_uri_t update = { .uri = "/api/update", .method = HTTP_POST, .handler = update_handler };
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &index));
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &status));
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &update));
    ESP_LOGI(TAG, "Web UI started");
    return ESP_OK;
}