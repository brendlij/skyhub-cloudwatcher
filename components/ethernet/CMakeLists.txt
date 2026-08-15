idf_component_register(SRCS "ethernet_manager.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_netif
                       PRIV_REQUIRES esp_driver_gpio esp_eth esp_common)