#pragma once

#include "esp_err.h"
#include "esp_http_server.h"

esp_err_t ota_manager_update_from_http(httpd_req_t *request);