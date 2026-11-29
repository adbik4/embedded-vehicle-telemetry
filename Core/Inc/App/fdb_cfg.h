#ifndef _FDB_CFG_H_
#define _FDB_CFG_H_

#include "stdint.h"
#include "stddef.h"
#include "settings.h"
#include "fdb_cfg.h"

#define FLASHDB_START  0x08100000UL
#define FLASHDB_SIZE (1024*1024)
#define BLOCK_SIZE (4*1024)

#define FDB_USING_FAL_MODE
#define FDB_USING_TSDB
#define FAL_PART_HAS_TABLE_CFG
#define FDB_WRITE_GRAN (64)

/* ===================== Flash device Configuration ========================= */
extern const struct fal_flash_dev stm32u3_internal_flash;

/* flash device table */
#define FAL_FLASH_DEV_TABLE                                          \
{                                                                    \
    &stm32u3_internal_flash,                                         \
}

/* ====================== Partition Configuration ========================== */
#ifdef FAL_PART_HAS_TABLE_CFG
/* partition table */
#define FAL_PART_TABLE                                                                                          \
{                                                                                                               \
    {FAL_PART_MAGIC_WORD, "fdb_user1", "stm32_internal", FLASHDB_START,  FLASHDB_SIZE/2, 0},                    \
    {FAL_PART_MAGIC_WORD, "fdb_user2", "stm32_internal", FLASHDB_START + FLASHDB_SIZE/2,  FLASHDB_SIZE/2, 0},   \
}
#endif /* FAL_PART_HAS_TABLE_CFG */

#endif /* _FDB_CFG_H_ */
