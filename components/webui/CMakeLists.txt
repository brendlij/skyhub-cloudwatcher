idf_component_register(SRCS "webui.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_http_server ethernet ota esp_timer heap)