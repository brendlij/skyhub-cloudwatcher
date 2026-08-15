#include "ethernet_manager.h"

#include "esp_check.h"
#include "esp_eth.h"
#include "esp_event.h"
#include "esp_log.h"

static const char *TAG = "ethernet";
static esp_eth_handle_t ethernet_handle;
static esp_netif_t *ethernet_netif;
static bool ethernet_connected;

static void ethernet_event_handler(void *arg, esp_event_base_t event_base,
                                   int32_t event_id, void *event_data)
{
    esp_eth_handle_t handle = *(esp_eth_handle_t *)event_data;
    uint8_t mac[6];

    switch (event_id) {
    case ETHERNET_EVENT_CONNECTED:
        ethernet_connected = true;
        ESP_ERROR_CHECK(esp_eth_ioctl(handle, ETH_CMD_G_MAC_ADDR, mac));
        ESP_LOGI(TAG, "Ethernet link up, MAC %02x:%02x:%02x:%02x:%02x:%02x",
                 mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        break;
    case ETHERNET_EVENT_DISCONNECTED:
        ethernet_connected = false;
        ESP_LOGI(TAG, "Ethernet link down");
        break;
    case ETHERNET_EVENT_START:
        ESP_LOGI(TAG, "Ethernet started");
        break;
    case ETHERNET_EVENT_STOP:
        ethernet_connected = false;
        ESP_LOGI(TAG, "Ethernet stopped");
        break;
    default:
        break;
    }
}

static void got_ip_event_handler(void *arg, esp_event_base_t event_base,
                                 int32_t event_id, void *event_data)
{
    const ip_event_got_ip_t *event = event_data;
    ESP_LOGI(TAG, "DHCP address: " IPSTR ", gateway: " IPSTR,
             IP2STR(&event->ip_info.ip), IP2STR(&event->ip_info.gw));
}

esp_err_t ethernet_manager_start(void)
{
    eth_mac_config_t mac_config = ETH_MAC_DEFAULT_CONFIG();
    eth_phy_config_t phy_config = ETH_PHY_DEFAULT_CONFIG();
    eth_esp32_emac_config_t emac_config = ETH_ESP32_EMAC_DEFAULT_CONFIG();

    phy_config.phy_addr = CONFIG_P4_ETH_PHY_ADDR;
    phy_config.reset_gpio_num = CONFIG_P4_ETH_PHY_RESET_GPIO;
    emac_config.smi_gpio.mdc_num = CONFIG_P4_ETH_MDC_GPIO;
    emac_config.smi_gpio.mdio_num = CONFIG_P4_ETH_MDIO_GPIO;

    esp_eth_mac_t *mac = esp_eth_mac_new_esp32(&emac_config, &mac_config);
    esp_eth_phy_t *phy = esp_eth_phy_new_ip101(&phy_config);
    if (mac == NULL || phy == NULL) {
        return ESP_ERR_NO_MEM;
    }

    esp_err_t err = esp_eth_driver_install(&(esp_eth_config_t)ETH_DEFAULT_CONFIG(mac, phy),
                                           &ethernet_handle);
    if (err != ESP_OK) {
        mac->del(mac);
        phy->del(phy);
        return err;
    }

    ethernet_netif = esp_netif_new(&(esp_netif_config_t)ESP_NETIF_DEFAULT_ETH());
    if (ethernet_netif == NULL) {
        return ESP_ERR_NO_MEM;
    }

    esp_eth_netif_glue_handle_t glue = esp_eth_new_netif_glue(ethernet_handle);
    ESP_RETURN_ON_ERROR(esp_netif_attach(ethernet_netif, glue), TAG, "attach netif failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(ETH_EVENT, ESP_EVENT_ANY_ID,
                                                    ethernet_event_handler, NULL),
                        TAG, "register Ethernet events failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_ETH_GOT_IP,
                                                    got_ip_event_handler, NULL),
                        TAG, "register IP event failed");
    return esp_eth_start(ethernet_handle);
}

esp_netif_t *ethernet_manager_get_netif(void)
{
    return ethernet_netif;
}

bool ethernet_manager_is_connected(void)
{
    return ethernet_connected;
}

esp_err_t ethernet_manager_get_mac(uint8_t mac[6])
{
    return ethernet_handle == NULL ? ESP_ERR_INVALID_STATE :
        esp_eth_ioctl(ethernet_handle, ETH_CMD_G_MAC_ADDR, mac);
}