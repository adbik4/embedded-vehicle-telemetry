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
  // TODO: The time should be non-volatile. I could do this by making the timestamp RTC-based. 
  // The RTC would run off of a CR2032 3.0V battery, which should last it a couple of years.
  // The RTC's date will come from the GNSS module and it's time could be disciplined using the PPS signal.
  // We'll use the System tick for now tho.
  return (fdb_time_t)xTaskGetTickCount();
}

bool storage_init(fdb_tsdb_t tsdb) {
    /* Set the lock and unlock callbacks */
    fdb_tsdb_control(tsdb, FDB_TSDB_CTRL_SET_LOCK, (void *)storage_lock);
    fdb_tsdb_control(tsdb, FDB_TSDB_CTRL_SET_UNLOCK, (void *)storage_unlock);

    /* Initialise the flashDB*/
    if (fdb_tsdb_init(tsdb, "usr1_log", "fdb_user1", storage_get_time, sizeof(SystemState_t), NULL) != FDB_NO_ERR) {
        return false;
    }

    if (fdb_tsdb_init(tsdb, "usr2_log", "fdb_user2", storage_get_time, sizeof(SystemState_t), NULL) != FDB_NO_ERR) {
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