#include "fal.h"
#include "fdb_cfg.h"
#include "stdint.h"
#include "stddef.h"

static int init(void) {
    return 1;
}

static int read(long offset, uint8_t *buf, size_t size) {
    return 0;
}

static int write(long offset, const uint8_t *buf, size_t size) {
    return 0;
}

static int erase(long offset, size_t size) {
    return 0;
}

const struct fal_flash_dev stm32u3_internal_flash =
{
    .name       = "stm32_internal",
    .addr       = FLASHDB_START,
    .len        = FLASHDB_SIZE,
    .blk_size   = BLOCK_SIZE,
    .ops        = {init, read, write, erase},
    .write_gran = FDB_WRITE_GRAN
};