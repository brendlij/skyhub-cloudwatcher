#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_netif.h"

esp_err_t ethernet_manager_start(void);
esp_netif_t *ethernet_manager_get_netif(void);
bool ethernet_manager_is_connected(void);
esp_err_t ethernet_manager_get_mac(uint8_t mac[6]);