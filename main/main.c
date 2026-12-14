#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "esp_mac.h"
#include "nvs_flash.h"

#include "hardware_config.h"

static const char *TAG = "quiz_btn";

static const uint8_t s_node_a_mac[ESP_NOW_ETH_ALEN] = NODE_A_MAC_ADDR;
static const uint8_t s_node_b_mac[ESP_NOW_ETH_ALEN] = NODE_B_MAC_ADDR;

static uint8_t s_self_address[ESP_NOW_ETH_ALEN] = {0};
static uint8_t s_peer_address[ESP_NOW_ETH_ALEN] = {0};
static struct_message_t s_tx_data;

static volatile bool s_packet_received = false;
static volatile char s_volatile_received_command = 0;

static uint32_t millis_now(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000ULL);
}

static uint32_t random_range_ms(uint32_t min_ms, uint32_t max_ms)
{
    if (max_ms <= min_ms) {
        return min_ms;
    }
    return min_ms + (esp_random() % (max_ms - min_ms + 1U));
}

static esp_err_t resolve_peer_from_self_mac(void)
{
    esp_err_t err = esp_efuse_mac_get_default(s_self_address);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read default MAC: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "Self MAC: " MACSTR, MAC2STR(s_self_address));

    if (memcmp(s_self_address, s_node_a_mac, ESP_NOW_ETH_ALEN) == 0) {
        memcpy(s_peer_address, s_node_b_mac, ESP_NOW_ETH_ALEN);
        ESP_LOGI(TAG, "Role: NODE_A -> Peer MAC: " MACSTR, MAC2STR(s_peer_address));
        return ESP_OK;
    }

    if (memcmp(s_self_address, s_node_b_mac, ESP_NOW_ETH_ALEN) == 0) {
        memcpy(s_peer_address, s_node_a_mac, ESP_NOW_ETH_ALEN);
        ESP_LOGI(TAG, "Role: NODE_B -> Peer MAC: " MACSTR, MAC2STR(s_peer_address));
        return ESP_OK;
    }

    ESP_LOGE(TAG, "Self MAC does not match NODE_A or NODE_B in hardware_config.h!");
    return ESP_ERR_INVALID_STATE;
}

static void send_command(char cmd)
{
    s_tx_data.command = cmd;
    esp_err_t err = esp_now_send(s_peer_address, (const uint8_t *)&s_tx_data, sizeof(s_tx_data));
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "esp_now_send error: %s", esp_err_to_name(err));
    }
}

static void on_data_recv(const esp_now_recv_info_t *recv_info, const uint8_t *incoming_data, int len)
{
    if (recv_info == NULL || recv_info->src_addr == NULL || incoming_data == NULL) {
        return;
    }

    // Принимаем пакеты только от настроенного второго узла
    if (memcmp(recv_info->src_addr, s_peer_address, ESP_NOW_ETH_ALEN) != 0) {
        return;
    }

    if (len == (int)sizeof(struct_message_t)) {
        const struct_message_t *msg = (const struct_message_t *)incoming_data;
        s_volatile_received_command = msg->command;
        s_packet_received = true;
    }
}

static void gpio_init_hw(void)
{
    gpio_config_t btn_cfg = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&btn_cfg));

    gpio_config_t out_cfg = {
        .pin_bit_mask = (1ULL << LED_GPIO) | (1ULL << ALARM_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&out_cfg));
    ESP_ERROR_CHECK(gpio_set_level(LED_GPIO, 0));
    ESP_ERROR_CHECK(gpio_set_level(ALARM_GPIO, 0));
}

static esp_err_t wifi_and_espnow_init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    wifi_init_config_t wifi_cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&wifi_cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    esp_err_t peer_resolve_err = resolve_peer_from_self_mac();
    if (peer_resolve_err != ESP_OK) {
        return peer_resolve_err;
    }

    esp_err_t now_err = esp_now_init();
    if (now_err != ESP_OK) {
        ESP_LOGE(TAG, "esp_now_init failed: %s", esp_err_to_name(now_err));
        return now_err;
    }

    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_data_recv));

    esp_now_peer_info_t peer_info = {0};
    memcpy(peer_info.peer_addr, s_peer_address, ESP_NOW_ETH_ALEN);
    peer_info.channel = 0;
    peer_info.ifidx = WIFI_IF_STA;
    peer_info.encrypt = false;

    esp_err_t peer_err = esp_now_add_peer(&peer_info);
    if (peer_err != ESP_OK) {
        ESP_LOGE(TAG, "esp_now_add_peer failed: %s", esp_err_to_name(peer_err));
        return peer_err;
    }

    return ESP_OK;
}

void app_main(void)
{
    gpio_init_hw();

    if (wifi_and_espnow_init() != ESP_OK) {
        ESP_LOGE(TAG, "Initialization aborted");
        return;
    }

    int last_button_state = 1; // HIGH при подтяжке к питанию
    bool locked = false;
    uint32_t lock_until = 0;
    bool extreme_close_hit = false;
    uint32_t evaluation_timeout = 0;

    bool alarm_active = false;
    uint32_t alarm_until = 0;

    while (1) {
        uint32_t current_millis = millis_now();

        if (alarm_active && (int32_t)(current_millis - alarm_until) >= 0) {
            alarm_active = false;
            gpio_set_level(ALARM_GPIO, 0);
        }

        if (locked && (int32_t)(current_millis - lock_until) >= 0) {
            locked = false;
            extreme_close_hit = false;
            alarm_active = false;
            gpio_set_level(LED_GPIO, 0);
            gpio_set_level(ALARM_GPIO, 0);
        }

        if (s_packet_received) {
            char c = s_volatile_received_command;
            s_packet_received = false;

            if (c == 'L') {
                locked = true;
                lock_until = current_millis + LOCK_DURATION_MS;
                extreme_close_hit = false;
                alarm_active = false;
                gpio_set_level(LED_GPIO, 0);
                gpio_set_level(ALARM_GPIO, 0);
            } else if (c == 'P' && !locked) {
                if (!extreme_close_hit) {
                    locked = true;
                    lock_until = current_millis + LOCK_DURATION_MS;
                    alarm_active = false;
                    gpio_set_level(LED_GPIO, 0);
                    gpio_set_level(ALARM_GPIO, 0);
                } else {
                    evaluation_timeout = current_millis + random_range_ms(RAND_EVAL_MIN_MS, RAND_EVAL_MAX_MS);
                }
            }
        }

        if (extreme_close_hit && !locked && (int32_t)(current_millis - evaluation_timeout) >= 0) {
            locked = true;
            lock_until = current_millis + LOCK_DURATION_MS;
            alarm_active = true;
            alarm_until = current_millis + ALARM_DURATION_MS;
            gpio_set_level(LED_GPIO, 1);
            gpio_set_level(ALARM_GPIO, 1);
            send_command('L');
            extreme_close_hit = false;
        }

        int current_button_state = gpio_get_level(BUTTON_GPIO);

        if (!locked && !extreme_close_hit && last_button_state == 1 && current_button_state == 0) {
            vTaskDelay(pdMS_TO_TICKS(DEBOUNCE_DELAY_MS));
            if (gpio_get_level(BUTTON_GPIO) == 0) {
                send_command('P');
                extreme_close_hit = true;
                evaluation_timeout = millis_now() + INITIAL_EVAL_DELAY_MS;
            }
        }

        last_button_state = current_button_state;
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
