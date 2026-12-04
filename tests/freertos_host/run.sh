#!/usr/bin/env bash
# Runs the STM32 FreeRTOS port, the FreeRTOS Cortex-M port and the ESP32 port
# on the FreeRTOS POSIX simulator (Linux host). The ESP32 variant uses the
# ESP-IDF header layout from esp32_stub and compiles the port into the test.
# Needs: FREERTOS_KERNEL=<FreeRTOS-Kernel checkout> (tested with V10.6.2)
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../src" && pwd)
OUT="$HERE/_build"
K=${FREERTOS_KERNEL:?set FREERTOS_KERNEL to a FreeRTOS-Kernel checkout}
rm -rf "$OUT" && mkdir -p "$OUT" && cd "$OUT"
P="$K/portable/ThirdParty/GCC/Posix"
INC="-I$HERE -I$HERE/../stm32/stub -I$SRC -I$K/include -I$P -I$P/utils"
KSRC="$K/tasks.c $K/queue.c $K/list.c $P/port.c $P/utils/wait_for_event.c $K/portable/MemMang/heap_3.c"
LIB="$SRC/logging_core.c $SRC/logging_format.c $SRC/backends/console.c $SRC/backends/file.c $SRC/backends/serial_stm32.c $SRC/platforms/stm32.c $SRC/platforms/freertos_cm.c"
FAIL=0
for variant in "stm32_all:-DSTM32F4 -DEXPECT_ALL=1" \
               "stm32_overflow:-DSTM32F4 -DEXPECT_ALL=0 -DLOGGING_MAX_TASKS=2" \
               "cm_all:-DLOGGING_FREERTOS_CM_SIM -DEXPECT_ALL=1" \
               "cm_overflow:-DLOGGING_FREERTOS_CM_SIM -DEXPECT_ALL=0 -DLOGGING_MAX_TASKS=2" \
               "esp32_all:-DESP_PLATFORM -DEXPECT_ALL=1 -I$HERE/esp32_stub"; do
    name=${variant%%:*}; flags=${variant#*:}
    gcc -std=gnu11 -g $flags $INC -o "t_$name" "$HERE/test_freertos_guard.c" $LIB $KSRC -lpthread \
        || { echo "FAIL build $name"; FAIL=1; continue; }
    timeout 60 "./t_$name" | sed "s/^/[$name] /" ; [ "${PIPESTATUS[0]}" -eq 0 ] || { echo "FAIL run $name"; FAIL=1; }
done
[ $FAIL -eq 0 ] && echo "FREERTOS HOST TESTS PASSED" || { echo "FREERTOS HOST TESTS FAILED"; exit 1; }
