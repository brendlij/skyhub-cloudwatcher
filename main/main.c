#include "esp_err.h"
#include "esp_event.h"
#include "esp_netif.h"

#include "ethernet_manager.h"
#include "webui.h"

void app_main(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(ethernet_manager_start());
    ESP_ERROR_CHECK(webui_start());
}