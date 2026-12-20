#include "COMmands.hpp"
#include "main.h"
#include "storage.hpp"
#include "etl/string.h"

extern struct fdb_tsdb tsdb;
extern UART_HandleTypeDef hcom_uart[COMn];

static etl::string<CSV_CHUNK_SIZE> csv_chunk{};

const std::map<uint32_t, COMmand_t> cmdlist {
    {0, {MAKE_CMD("DUMP_CSV"), Dump_CSV_Handler}},
    {1, {MAKE_CMD("CLEAR_DB"), Clear_DB_Handler}}
};

void Dump_CSV_Handler() {
    IterationContext ctx(&csv_chunk);

    /* Insert metadata */
    csv_chunk.append("__START(v01)__\n");
    csv_chunk.append("unix_time;uid;sys_time;yaw;pitch;roll;heading;speed;lat;lat_area;lon;lon_area;enable_6x;accel_x;accel_y;accel_z;gyro_x;gyro_y;gyro_z;mag_x;mag_y;mag_z\n");
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t *)csv_chunk.c_str(), csv_chunk.size(), HAL_MAX_DELAY);
    ctx.clear_chunk();

    /* query all TSL in TSDB by iterator and by time */
    do {
      fdb_tsl_iter_by_time(
        &tsdb,
        ctx.last_timestamp + 1,
        ctx.end_timestamp,
        parser_callback,
        &ctx
      );

      HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t *)csv_chunk.c_str(), csv_chunk.size(), HAL_MAX_DELAY);
      ctx.clear_chunk();
    } while (!ctx.finished);

    /* Insert footer */
    csv_chunk.append("__END__\n");
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t *)csv_chunk.c_str(), csv_chunk.size(), HAL_MAX_DELAY);
    ctx.clear_chunk();
}

void Clear_DB_Handler() {
    fdb_tsl_clean(&tsdb);
}