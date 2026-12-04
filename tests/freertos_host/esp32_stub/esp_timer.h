/* ESP-IDF esp_timer on the FreeRTOS POSIX simulator (tests only) */
#ifndef TEST_ESP32_STUB_ESP_TIMER_H
#define TEST_ESP32_STUB_ESP_TIMER_H

#include <stdint.h>

/* Supplied by the test: microseconds since start */
int64_t esp_timer_get_time(void);

#endif
