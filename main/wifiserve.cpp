#include "public.h"
#include <stdlib.h>

#include "mdns.h"
#include "esp_http_server.h"
#include "webpage.h"
#include "cJSON.h"

static const char TAG[] = "Server";
const char* dns_name = "esp32";

esp_err_t page_handle(httpd_req_t *r);
esp_err_t handle_led(httpd_req_t *r);
esp_err_t scn_wifi(httpd_req_t *r);

httpd_uri_t page = {
    .uri      = "/",
    .method   = HTTP_GET,
    .handler  = page_handle,
    .user_ctx = nullptr
};
httpd_uri_t led = {
    .uri      = "/led",
    .method   = HTTP_POST,
    .handler  = handle_led,
    .user_ctx = nullptr
};
httpd_uri_t scn = {
    .uri      = "/wifi-scan",
    .method   = HTTP_POST,
    .handler  = scn_wifi,
    .user_ctx = nullptr
};

void http_serve(void*) // Main func
{
    gpio_reset_pin(led_pin);
    gpio_set_direction(led_pin, GPIO_MODE_OUTPUT);
    gpio_set_level(led_pin, 0);

    if (mdns_init() == ESP_OK) {
        mdns_hostname_set(dns_name);
        ESP_LOGI(TAG, "mDNS responder started. Access via: http://%s.local", dns_name);
    }

    httpd_handle_t server = nullptr;
    httpd_config_t server_conf = HTTPD_DEFAULT_CONFIG();

    ESP_LOGI(TAG, "Starting server on port: %d", server_conf.server_port);
    if (httpd_start(&server, &server_conf) != ESP_OK) {
        ESP_LOGW(TAG, "Err starting server!");
        return;
    }

    httpd_register_uri_handler(server, &page);
    httpd_register_uri_handler(server, &led);
    httpd_register_uri_handler(server, &scn);

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
} // HTTP serve

esp_err_t page_handle(httpd_req_t *r)
{
    httpd_resp_set_hdr(r, "Content-Encoding", "gzip");
    httpd_resp_set_type(r, "text/html");
    // httpd_resp_set_status(r, "200 OK");
    httpd_resp_send(r, (const char*)webpage, webpage_len);

    return ESP_OK;
}

esp_err_t handle_led(httpd_req_t *r)
{
    char buf[30]{0};
    int len = httpd_req_recv(r, buf, sizeof(buf) - 1);

    if (len < 1) {
        httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Bad Request");
        return ESP_FAIL;
    }

    buf[len] = '\0';

    ESP_LOGI(TAG, "Received from client: %s", buf);

    if (strstr(buf, "on"))       gpio_set_level(led_pin, 1);
    else if (strstr(buf, "off")) gpio_set_level(led_pin, 0);
    else {
        httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Bad Request");
        return ESP_FAIL;
    }

    httpd_resp_set_type(r, "text/plain");
    httpd_resp_send(r, "OK", HTTPD_RESP_USE_STRLEN);

    return ESP_OK;
}

esp_err_t scn_wifi(httpd_req_t *r) {
    uint16_t ap_num{};
    esp_wifi_scan_start(nullptr, true);
    esp_wifi_scan_get_ap_num(&ap_num);

    httpd_resp_set_type(r, "application/json");
    if (ap_num == 0){
        httpd_resp_send(r, "[]", HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
    }

    wifi_ap_record_t *ap_rec = (wifi_ap_record_t*)malloc(ap_num * sizeof(wifi_ap_record_t));
    esp_wifi_scan_get_ap_records(&ap_num, ap_rec);

    cJSON *json_rec = cJSON_CreateArray();
    for (int i = 0; i < ap_num; i++){
        cJSON *item = cJSON_CreateObject();
        cJSON_AddStringToObject(item, "ssid", (const char*)ap_rec[i].ssid);
        cJSON_AddNumberToObject(item, "rssi", ap_rec[i].rssi);
        cJSON_AddItemToArray(json_rec, item);
    }
    char *send_rec = cJSON_PrintUnformatted(json_rec);

    httpd_resp_send(r, send_rec, HTTPD_RESP_USE_STRLEN);

    cJSON_free(send_rec);
    cJSON_Delete(json_rec);
    free(ap_rec);

    return ESP_OK;
}
