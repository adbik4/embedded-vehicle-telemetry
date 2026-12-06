#include "storage.hpp"

#include <etl/string.h>
#include <etl/format.h>
#include "App/system_state.hpp"
#include "App/utilities.hpp"
#include "FreeRTOS.h"
#include "fdb_def.h"
#include "settings.h"
#include "task.h"
#include <flashdb.h>

extern struct fdb_tsdb tsdb;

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

bool parser_callback(fdb_tsl_t tsl, void* arg) {
  // TODO: add user ids

  auto ctx = reinterpret_cast<IterationContext*>(arg);

  struct fdb_blob blob{};
  SystemState_t state{};

  // extract the current database entry
  fdb_blob_read((fdb_db_t)&tsdb, fdb_tsl_to_blob(tsl, fdb_blob_make(&blob, &state, sizeof(SystemState_t))));
  
  // parse and append it to the output buffer
  etl::string<CSV_CHUNK_SIZE> entry;
  etl::format_to(entry, "{};{};{};{};{};{};{};{};{};{};{};{};{};{};{};{};{};{};{};{};{}\n",
    tsl->time,
    state.timestamp_us,
    state.mfx.sensor_fusion.rotation[0],
    state.mfx.sensor_fusion.rotation[1],
    state.mfx.sensor_fusion.rotation[2],
    state.mfx.sensor_fusion.heading,
    state.gnss.Speed,
    state.gnss.Lat,
    state.gnss.Lat_area,
    state.gnss.Lon,
    state.gnss.Lon_area,
    state.mfx.enable_6x,
    state.mfx.sensor_fusion.linear_acceleration[0],
    state.mfx.sensor_fusion.linear_acceleration[1],
    state.mfx.sensor_fusion.linear_acceleration[2],
    state.angular_rate[0],
    state.angular_rate[1],
    state.angular_rate[2],
    state.mag_field[0],
    state.mag_field[1],
    state.mag_field[2]
  );

  if (ctx->out_buf->available() < entry.length()) {
    ctx->last_timestamp = tsl->time - 1;
    return true;  // interrupt db iteration so the ExportTask can flush the buffer
  } 
  else {
    if (tsl->time == ctx->end_timestamp) {
      ctx->finished = true;
    }
    ctx->out_buf->append(entry);
  }

  return false;
}

IterationContext::IterationContext(etl::string<CSV_CHUNK_SIZE>* out_buf) : out_buf(out_buf), last_timestamp(0), finished(false) {
    clear_chunk();

    /* Get the end timestamp */
    fdb_tsdb_control(
        &tsdb,
        FDB_TSDB_CTRL_GET_LAST_TIME,
        &end_timestamp
    );
};