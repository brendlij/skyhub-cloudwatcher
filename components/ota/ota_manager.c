#include "ota_manager.h"

#include "esp_log.h"
#include "esp_ota_ops.h"

static const char *TAG = "ota";

esp_err_t ota_manager_update_from_http(httpd_req_t *request)
{
    if (request->content_len <= 0) {
        return ESP_ERR_INVALID_SIZE;
    }

    const esp_partition_t *partition = esp_ota_get_next_update_partition(NULL);
    if (partition == NULL) {
        return ESP_ERR_NOT_FOUND;
    }

    esp_ota_handle_t handle;
    esp_err_t err = esp_ota_begin(partition, request->content_len, &handle);
    if (err != ESP_OK) {
        return err;
    }

    char buffer[4096];
    int remaining = request->content_len;
    while (remaining > 0) {
        int received = httpd_req_recv(request, buffer,
                                      remaining > sizeof(buffer) ? sizeof(buffer) : remaining);
        if (received <= 0) {
            esp_ota_abort(handle);
            return received == HTTPD_SOCK_ERR_TIMEOUT ? ESP_ERR_TIMEOUT : ESP_FAIL;
        }
        err = esp_ota_write(handle, buffer, received);
        if (err != ESP_OK) {
            esp_ota_abort(handle);
            return err;
        }
        remaining -= received;
    }

    err = esp_ota_end(handle);
    if (err != ESP_OK) {
        return err;
    }
    ESP_LOGI(TAG, "Validated firmware image in %s", partition->label);
    return esp_ota_set_boot_partition(partition);
}