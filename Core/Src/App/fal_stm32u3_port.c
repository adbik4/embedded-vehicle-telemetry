#include "fal.h"
#include "fdb_cfg.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "stm32u3xx_hal.h"

const struct fal_flash_dev stm32u3_internal_flash;

static int ef_err_port_cnt = 0;
int on_ic_read_cnt  = 0;
int on_ic_write_cnt = 0;

static int init(void) {
    return 1;
}

static int is_valid_range(long offset, size_t size)
{
    if (offset < 0 || (unsigned long)offset > stm32u3_internal_flash.len) {
        return 0;
    }

    return size <= stm32u3_internal_flash.len - (size_t)offset;
}

static int read(long offset, uint8_t *buf, size_t size)
{
    size_t i;
    uint32_t addr;

    if (!is_valid_range(offset, size) || (size != 0 && buf == NULL)) {
        return -1;
    }

    addr = stm32u3_internal_flash.addr + (uint32_t)offset;
    if (addr % 4 != 0) {
        ef_err_port_cnt++;
    }

    for (i = 0; i < size; i++, addr++, buf++)
    {
        *buf = *(volatile uint8_t *)(uintptr_t)addr;
    }
    on_ic_read_cnt++;
    return size;
}

static int write(long offset, const uint8_t *buf, size_t size) {
    size_t i;
    uint32_t addr;

    if (!is_valid_range(offset, size) || (size != 0 && buf == NULL) ||
        (offset % sizeof(uint64_t)) != 0 || (size % sizeof(uint64_t)) != 0) {
        return -1;
    }
    if (size == 0) {
        return 0;
    }

    addr = stm32u3_internal_flash.addr + (uint32_t)offset;
    if (addr % 4 != 0) {
        ef_err_port_cnt++;
    }

    if (HAL_FLASH_Unlock() != HAL_OK) {
        return -1;
    }
    for (i = 0; i < size; i += sizeof(uint64_t), buf += sizeof(uint64_t), addr += sizeof(uint64_t)) {
        uint64_t write_data;
        uint64_t read_data;

        memcpy(&write_data, buf, sizeof(write_data));
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, addr,
                              (uint32_t)(uintptr_t)&write_data) != HAL_OK) {
            HAL_FLASH_Lock();
            return -1;
        }
        read_data = *(volatile uint64_t *)(uintptr_t)addr;
        if (read_data != write_data) {
            HAL_FLASH_Lock();
            return -1;
        }
    }
    HAL_FLASH_Lock();

    on_ic_write_cnt++;
    return size;
}

static int erase(long offset, size_t size) {
    uint32_t addr;
    HAL_StatusTypeDef flash_status;
    size_t erase_pages, i;
    uint32_t page_error = 0;
    FLASH_EraseInitTypeDef erase_init = {0};

    if (!is_valid_range(offset, size) ||
        ((stm32u3_internal_flash.addr + (uint32_t)offset) % FLASH_PAGE_SIZE) != 0 ||
        (size % FLASH_PAGE_SIZE) != 0) {
        return -1;
    }
    if (size == 0) {
        return 0;
    }

    addr = stm32u3_internal_flash.addr + (uint32_t)offset;
    erase_pages = size / FLASH_PAGE_SIZE;
    erase_init.TypeErase = FLASH_TYPEERASE_PAGES;
    erase_init.Banks = FLASH_BANK_2;
    erase_init.NbPages = 1;

    if (HAL_FLASH_Unlock() != HAL_OK) {
        return -1;
    }
    for (i = 0; i < erase_pages; i++) {
        erase_init.Page = (addr - (FLASH_BASE_NS + FLASH_BANK_SIZE)) / FLASH_PAGE_SIZE + (uint32_t)i;
        flash_status = HAL_FLASHEx_Erase(&erase_init, &page_error);
        if (flash_status != HAL_OK) {
            HAL_FLASH_Lock();
            return -1;
        }
    }
    HAL_FLASH_Lock();

    return size;
}

const struct fal_flash_dev stm32u3_internal_flash =
{
    .name       = "stm32_internal",
    .addr       = FLASHDB_START,
    .len        = FLASHDB_SIZE,
    .blk_size   = PAGE_SIZE,
    .ops        = {init, read, write, erase},
    .write_gran = FDB_WRITE_GRAN
};