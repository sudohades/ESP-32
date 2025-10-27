/* Blink Example

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/
#include <stdio.h>
#include <stdlib.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "led_strip.h"
#include "sdkconfig.h"

#include "entry_txt.h"

#define LED_GPIO 2

static void blink_led(int gpio_num, int delay_ms)
{
    gpio_reset_pin(gpio_num);
    gpio_set_direction(gpio_num, GPIO_MODE_OUTPUT);

    printf("\nBlinking LED on GPIO %d with a delay of %d ms\n", gpio_num, delay_ms);

    for (int i = 0; i < 20; i++) {
        gpio_set_level(gpio_num, 1);
        vTaskDelay(pdMS_TO_TICKS(delay_ms));

        gpio_set_level(gpio_num, 0);
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }

    gpio_set_level(gpio_num, 0);  
}

static void wifi_scan(void)
{
    esp_err_t ret;
    uint16_t ap_count = 0;
    wifi_ap_record_t *ap_records = NULL;

    esp_log_level_set("*", ESP_LOG_WARN);

    ret = nvs_flash_init();

    if(ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    wifi_scan_config_t scan_config = {
        .ssid = NULL,
        .bssid = NULL,
        .channel = 0,
        .show_hidden = true
    };

    printf("\nSCANNING AVAILABLE NETWORKS...\n");
    ESP_ERROR_CHECK(esp_wifi_scan_start(&scan_config, true));

    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_num(&ap_count));
    ap_records = malloc(sizeof(wifi_ap_record_t) *ap_count);
    if (ap_records == NULL) {
        printf("Memory allocation Failed\n");
        return;
    }
    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(&ap_count, ap_records));

    for (int i = 0; i < ap_count - 1; i++) {
        for (int j = i+ 1; j < ap_count; j++) {
            if (ap_records[j].rssi > ap_records[i].rssi) {
                wifi_ap_record_t temp = ap_records[i];
                ap_records[i] = ap_records[j];
                ap_records[j] = temp;
            }
        } 
    }

    printf("Nearest WiFi networks:\n");
    int limit = (ap_count > 8) ? 8 : ap_count;
    for (int i = 0; i < limit; i++) {
        printf("%2d. SSID: %-32s RSSI: %-4d dBm Channel: %2d\n",
               i + 1, (char *)ap_records[i].ssid, ap_records[i].rssi,
               ap_records[i].primary);
    }

    free(ap_records);
    esp_wifi_stop();
    esp_wifi_deinit();
}

void app_main(void)
{   
    fwrite(entry_txt, 1, entry_txt_len, stdout);
    wifi_scan();

    blink_led(LED_GPIO, 500);
}