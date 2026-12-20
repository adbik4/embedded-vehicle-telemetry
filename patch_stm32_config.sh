#!/bin/bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# Helper: append a line after a matching pattern, only if absent.
insert_after_once() {
    local file="$1"
    local pattern="$2"
    local line="$3"

    if ! grep -Fq "$line" "$file"; then
        sed -i "/$pattern/a\\
$line" "$file"
    fi
}

# Core/Src/main.cpp
MAIN_FILE="$ROOT/Core/Src/main.cpp"

sed -i \
    -e '/MX_Library_Init();/d' \
    -e '/MX_Library_Process();/d' \
    -e '/osKernelStart();/i\  printf("Embedded Vehicle Telemetry initialised successfully.\\r\\n");' \
    "$MAIN_FILE"

if ! grep -q 'STM32_PATCH_VCP_RX' "$MAIN_FILE"; then
    sed -i \
        '/BSP_COM_Init(COM1, &BspCOMInit)/,/^  }/{
            /^  }/a\
\
  /* STM32_PATCH_VCP_RX */\
  /* Enable interrupts for the VIRTUAL COM port */\
  HAL_NVIC_SetPriority(USART1_IRQn, 5, 0);\
  HAL_NVIC_EnableIRQ(USART1_IRQn);\
\
  /* Start listening for UART messages */\
  HAL_UARTEx_ReceiveToIdle_IT(&hcom_uart[COM1], (uint8_t*)&com_buf, 16); \
  HAL_UARTEx_ReceiveToIdle_IT(&huart4, (uint8_t*)&uart_buf, UART_BUF_SIZE - 1); \
        }' \
        "$MAIN_FILE"
fi

# Core/Inc/stm32u3xx_nucleo_conf.h
CONF_FILE="$ROOT/Core/Inc/stm32u3xx_nucleo_conf.h"

if ! grep -Eq '^#define USE_NUCLEO_144([[:space:]]|$)' "$CONF_FILE"; then
    sed -i \
        '/#define USE_BSP_COM_FEATURE[[:space:]]*1U/a\
#define USE_NUCLEO_144                      1U' \
        "$CONF_FILE"
fi

# Library/App/app_algobuild.c
ALGOBUILD_FILE="$ROOT/Library/App/app_algobuild.c"

sed -i \
    -e 's/BUTTON_KEY/BUTTON_USER/g' \
    -e 's/\<LED2\>/LED_RED/g' \
    -e '/\/\* Initialize selected USART \*\//,+1d' \
    -e '/^void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef \*htim)/,/^}/d' \
    "$ALGOBUILD_FILE"

# Library/Target/com.c
COM_FILE="$ROOT/Library/Target/com.c"

sed -i \
    's/__HAL_DMA_GET_TE_FLAG_INDEX(handle_dma)/DMA_FLAG_DTE/g' \
    "$COM_FILE"

if ! grep -q '^#define COM1 0U$' "$COM_FILE"; then
    sed -i \
        '/^#define UART_MSG_MAX_SIZE TMsg_MaxLen$/a\
#define COM1 0U' \
        "$COM_FILE"
fi

# cmake/stm32cubemx/CMakeLists.txt
CMAKE_FILE="$ROOT/cmake/stm32cubemx/CMakeLists.txt"

sed -i \
    -e 's/target_link_libraries(${CMAKE_PROJECT_NAME} ${MX_LINK_LIBS})/target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE ${MX_LINK_LIBS})/' \
    "$CMAKE_FILE"

# Replace source paths literally and only when the extension is .c.
sed -i \
    -e 's|${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/app_freertos\.c$|${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/app_freertos.cpp|' \
    -e 's|${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/main\.c$|${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/main.cpp|' \
    -e 's|${CMAKE_CURRENT_SOURCE_DIR}/../../Library/Target/custom_mems_control_ex\.c$|${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/custom_mems_control_ex.c|' \
    "$CMAKE_FILE"

# Add custom_algobuild.c only once.
insert_after_once \
    "$CMAKE_FILE" \
    'custom_mems_control_ex\.c' \
    '    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/custom_algobuild.c'

# Core/Src/app_freertos.cpp
FREERTOS_FILE="$ROOT/Core/Src/app_freertos.cpp"

sed -i -E \
    -e 's/uint32_t SystemTaskBuffer\[ *[0-9]+ *\]/uint32_t SystemTaskBuffer[ SYSTEM_TASK_STACK_SIZE ]/' \
    -e 's/\.priority[[:space:]]*=[[:space:]]*\(osPriority_t\)[[:space:]]*[[:alpha:]_]+[[:space:]]*,/.priority = SYSTEM_TASK_PRIO,/' \
    "$FREERTOS_FILE"

# Library/App/ab_libraries.h
LIBRARIES_FILE="$ROOT/Library/App/ab_libraries.h"

sed -i \
    -e 's/#define MotionFX_6X  0/#define MotionFX_6X  1/' \
    -e 's/#define MotionFX_9X  0/#define MotionFX_9X  1/' \
    "$LIBRARIES_FILE"

if ! grep -Eq '^#define MotionFX[[:space:]]+1([[:space:]]|$)' "$LIBRARIES_FILE"; then
    sed -i \
        '/#define MotionFX_9X/a #define MotionFX     1' \
        "$LIBRARIES_FILE"
fi

# Generate FlashDB configuration from the linker memory map.
LD_FILE="$ROOT/STM32U3C5xx_FLASH.ld"
FLASH_CFG_FILE="$ROOT/Core/Inc/App/flash_cfg.h"

python3 - "$LD_FILE" "$FLASH_CFG_FILE" <<'PY'
import re
import sys
from pathlib import Path

ld_file = Path(sys.argv[1])
output = Path(sys.argv[2])

if not ld_file.is_file():
    raise SystemExit(f"Error: Linker script not found: {ld_file}")

source = ld_file.read_text()

def find_region(name):
    pattern = (
        rf'\b{re.escape(name)}\s*\([^)]*\)\s*:\s*'
        rf'ORIGIN\s*=\s*(0x[0-9a-fA-F]+|\d+)\s*,\s*'
        rf'LENGTH\s*=\s*(0x[0-9a-fA-F]+|\d+K?|\d+M?)'
    )

    match = re.search(pattern, source, re.IGNORECASE)

    if not match:
        raise ValueError(f"Memory region '{name}' not found.")

    def parse_size(value):
        value = value.upper()

        if value.endswith("K"):
            return int(value[:-1], 0) * 1024
        if value.endswith("M"):
            return int(value[:-1], 0) * 1024 * 1024

        return int(value, 0)

    return tuple(parse_size(v) for v in match.groups())


flash_start, flash_length = find_region("FLASH")
db_start, db_size = find_region("FLASHDB")

# Validate memory layout.
flash_end = flash_start + flash_length

if db_size <= 0:
    raise ValueError("FLASHDB size must be positive.")

if db_start < flash_start or db_start + db_size > 0x08200000:
    raise ValueError("FLASHDB partition is outside STM32U3C5 Flash.")

if db_start % 4096 or db_size % 4096:
    raise ValueError("FLASHDB must be aligned to 4 KB pages.")

if db_start < flash_end and db_start + db_size > flash_start:
    raise ValueError("FLASHDB overlaps the application FLASH region.")

db_offset = db_start - 0x08000000

content = f"""\
#ifndef APP_FLASH_CFG_H
#define APP_FLASH_CFG_H

#include <stdint.h>
#include <stddef.h>

/* Automatically generated from {ld_file.name}. */
/* Do not edit manually. */

#define FLASHDB_START  0x{db_start:08X}UL
#define FLASHDB_SIZE   0x{db_size:X}UL
#define FLASHDB_OFFSET 0x{db_offset:X}UL
#define PAGE_SIZE (4*1024)


#endif /* APP_FLASH_CFG_H */
"""

output.parent.mkdir(parents=True, exist_ok=True)
output.write_text(content)

print(f"Generated {output}")
print(f"  FLASHDB_START  = 0x{db_start:08X}")
print(f"  FLASHDB_SIZE   = 0x{db_size:X} ({db_size // 1024} KB)")
print(f"  FLASHDB_OFFSET = 0x{db_offset:X}")
PY

# Remove unnecessary files.
rm -f \
    "$ROOT/Core/Src/main.c" \
    "$ROOT/Core/Src/app_freertos.c"

echo "STM32 patches applied successfully."
echo ""
echo "Remember to revert changes to app_algobuilder.c :)"