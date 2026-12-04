/* ESP-IDF header layout on the FreeRTOS POSIX simulator (tests only) */
#ifndef TEST_ESP32_STUB_FREERTOS_H
#define TEST_ESP32_STUB_FREERTOS_H

#include <FreeRTOS.h>

/* ESP-IDF port function, supplied by the test: true inside an interrupt handler */
BaseType_t xPortInIsrContext(void);

#endif
