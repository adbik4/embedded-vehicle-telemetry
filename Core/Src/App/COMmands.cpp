#include "COMmands.hpp"
#include "main.h"
#include "storage.hpp"
#include "etl/string.h"

extern UART_HandleTypeDef hcom_uart[COMn];

static etl::string<CSV_CHUNK_SIZE> csv_chunk{};

const std::map<uint32_t, COMmand_t> cmdlist {
    {0, {MAKE_CMD("DUMP_CSV"), Dump_CSV_Handler}},
    {1, {MAKE_CMD("CLEAR_DB"), Clear_DB_Handler}}
};

void Dump_CSV_Handler() {
    IterationContext ctx_user1(&csv_chunk, &tsdb_user1);
    IterationContext ctx_user2(&csv_chunk, &tsdb_user2);

    /* Insert metadata */
    csv_chunk.append("__START(v01)__\n");
    csv_chunk.append("unix_time;uid;sys_time;yaw;pitch;roll;heading;speed;lat;lat_area;lon;lon_area;enable_6x;accel_x;accel_y;accel_z;gyro_x;gyro_y;gyro_z;mag_x;mag_y;mag_z\n");
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t *)csv_chunk.c_str(), csv_chunk.size(), HAL_MAX_DELAY);
    ctx_user1.clear_chunk();
    ctx_user2.clear_chunk();

    /* query all TSL in TSDB by iterator and by time */
    do {
      ctx_user1.begin_iteration();
      fdb_tsl_iter_by_time(
        ctx_user1.db,
        ctx_user1.last_timestamp + 1,
        ctx_user1.end_timestamp,
        parser_callback,
        &ctx_user1
      );

      HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t *)csv_chunk.c_str(), csv_chunk.size(), HAL_MAX_DELAY);
      ctx_user1.clear_chunk();

      if (!ctx_user1.buffer_interrupted &&
          (!ctx_user1.iteration_progress ||
           ctx_user1.last_seen_timestamp >= ctx_user1.end_timestamp)) {
        ctx_user1.finished = true;
      }
    } while (!ctx_user1.finished);

    do {
      ctx_user2.begin_iteration();
      fdb_tsl_iter_by_time(
        ctx_user2.db,
        ctx_user2.last_timestamp + 1,
        ctx_user2.end_timestamp,
        parser_callback,
        &ctx_user2
      );

      HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t *)csv_chunk.c_str(), csv_chunk.size(), HAL_MAX_DELAY);
      ctx_user2.clear_chunk();

      if (!ctx_user2.buffer_interrupted &&
          (!ctx_user2.iteration_progress ||
           ctx_user2.last_seen_timestamp >= ctx_user2.end_timestamp)) {
        ctx_user2.finished = true;
      }
    } while (!ctx_user2.finished);

    /* Insert footer */
    csv_chunk.append("__END__\n");
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t *)csv_chunk.c_str(), csv_chunk.size(), HAL_MAX_DELAY);
    ctx_user1.clear_chunk();
    ctx_user2.clear_chunk();
}

void Clear_DB_Handler() {
    fdb_tsl_clean(&tsdb_user1);
    fdb_tsl_clean(&tsdb_user2);
}