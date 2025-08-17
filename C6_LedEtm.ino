#include <driver/gpio_filter.h>
#include <driver/gpio_etm.h>
#include <esp_etm.h>
#include <Arduino.h>

constexpr uint8_t LED_PIN = 8;
constexpr uint8_t LED_LEVEL = LOW;

constexpr uint8_t BTN_PIN = 9;
constexpr uint8_t BTN_LEVEL = LOW;

gpio_glitch_filter_handle_t btn_filter = nullptr;
esp_etm_event_handle_t btn_event = nullptr;
esp_etm_task_handle_t led_task = nullptr;
esp_etm_channel_handle_t etm_channel = nullptr;

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, ! LED_LEVEL);
  pinMode(BTN_PIN, INPUT_PULLUP);

  {
/*
    const gpio_pin_glitch_filter_config_t filter_cfg = {
      .clk_src = GLITCH_FILTER_CLK_SRC_DEFAULT,
      .gpio_num = (gpio_num_t)BTN_PIN
    };

    ESP_ERROR_CHECK(gpio_new_pin_glitch_filter(&filter_cfg, &btn_filter));
*/
    const gpio_flex_glitch_filter_config_t filter_cfg = {
      .clk_src = GLITCH_FILTER_CLK_SRC_XTAL, // GLITCH_FILTER_CLK_SRC_DEFAULT
      .gpio_num = (gpio_num_t)BTN_PIN,
      .window_width_ns = 1599, // 799
      .window_thres_ns = 1599 // 799
    };

    ESP_ERROR_CHECK(gpio_new_flex_glitch_filter(&filter_cfg, &btn_filter));
  }
  ESP_ERROR_CHECK(gpio_glitch_filter_enable(btn_filter));

  {
    const gpio_etm_event_config_t event_cfg = {
      .edge = GPIO_ETM_EVENT_EDGE_NEG
    };

    ESP_ERROR_CHECK(gpio_new_etm_event(&event_cfg, &btn_event));
  }
  ESP_ERROR_CHECK(gpio_etm_event_bind_gpio(btn_event, BTN_PIN));

  {
    const gpio_etm_task_config_t task_cfg = {
      .action = GPIO_ETM_TASK_ACTION_TOG
    };

    ESP_ERROR_CHECK(gpio_new_etm_task(&task_cfg, &led_task));
  }
  ESP_ERROR_CHECK(gpio_etm_task_add_gpio(led_task, LED_PIN));

  {
    const esp_etm_channel_config_t channel_cfg = {
      .flags = {
        .allow_pd = 0
      }
    };

    ESP_ERROR_CHECK(esp_etm_new_channel(&channel_cfg, &etm_channel));
  }
  ESP_ERROR_CHECK(esp_etm_channel_connect(etm_channel, btn_event, led_task));
  ESP_ERROR_CHECK(esp_etm_channel_enable(etm_channel));
}

void loop() {
  Serial.printf("Uptime %lu sec.\n", millis() / 1000);
  delay(1000);
}
