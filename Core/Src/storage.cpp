#include "storage.hpp"
#include "App/system_state.hpp"
#include "App/utilities.hpp"
#include "FreeRTOS.h"
#include "task.h"

static void storage_lock(fdb_db_t db)
{
  (void)db;
  taskENTER_CRITICAL();
}

static void storage_unlock(fdb_db_t db)
{
  (void)db;
  taskEXIT_CRITICAL();
}

static fdb_time_t storage_get_time(void)
{
  return (fdb_time_t)xTaskGetTickCount();
}

bool storage_init(fdb_tsdb_t tsdb) {
    /* Set the lock and unlock callbacks */
    fdb_tsdb_control(tsdb, FDB_TSDB_CTRL_SET_LOCK, (void *)storage_lock);
    fdb_tsdb_control(tsdb, FDB_TSDB_CTRL_SET_UNLOCK, (void *)storage_unlock);

    /* Initialise the flashDB*/
    if (fdb_tsdb_init(tsdb, "usr1_log", "fdb_tsdb1", storage_get_time, sizeof(SystemState_t), NULL) != FDB_NO_ERR) {
        PRINT_DEBUG("[Storage Task] Failed to initialise flashDB for user 1");
        return false;
    }

    if (fdb_tsdb_init(tsdb, "usr2_log", "fdb_tsdb2", storage_get_time, sizeof(SystemState_t), NULL) != FDB_NO_ERR) {
        PRINT_DEBUG("[Storage Task] Failed to initialise flashDB for user 2");
        return false;
    }

    /* Enable circular entry mode */
    bool rollover = true;
    fdb_tsdb_control(
        tsdb,
        FDB_TSDB_CTRL_SET_ROLLOVER,
        &rollover
    );

    return true;
}