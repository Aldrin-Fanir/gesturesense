#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char* TAG = "main";

extern "C" void app_main(void)   // code starts from here
{
    int count = 0;
    while (true) {               // continuously run the loop
        ESP_LOGI(TAG, "Hello from GestureSense! count=%d", count++);
        vTaskDelay(pdMS_TO_TICKS(1000));   // one second delay
    }
}