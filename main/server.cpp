#include "public.h"

#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi_default.h"

static const char TAG[] = "Main";
constexpr uint8_t ap_ssid[] = "ESP32_WEB";
constexpr uint8_t ap_pass[] = "";

extern "C" void app_main(void)
{
    // WiFi init
    esp_err_t nvs_ret = nvs_flash_init();
    wifi_init_config_t wifi_initconf = WIFI_INIT_CONFIG_DEFAULT();
    wifi_config_t wifi_conf{};
    memcpy(wifi_conf.ap.ssid, ap_ssid, strlen((const char*)ap_ssid));
    wifi_conf.ap.authmode = WIFI_AUTH_OPEN;
    wifi_conf.ap.max_connection = 4;

    if (nvs_ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        nvs_ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_ap();

    esp_wifi_init(&wifi_initconf);
    esp_wifi_set_mode(WIFI_MODE_APSTA);
    esp_wifi_set_config(WIFI_IF_AP, &wifi_conf);
    esp_wifi_start();
    // WiFi init

    xTaskCreatePinnedToCore(http_serve, "SERVER",
        8192, nullptr, 2, nullptr, 0);

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
