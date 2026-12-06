#pragma once

#include "settings.h"
#include <flashdb.h>
#include <etl/string.h>

class IterationContext {
public:
    etl::string<CSV_CHUNK_SIZE>* out_buf;
    fdb_time_t last_timestamp;
    fdb_time_t end_timestamp;
    bool finished;

    IterationContext(etl::string<CSV_CHUNK_SIZE>* out_buf);

    void clear_chunk() { out_buf->erase(out_buf->begin(), out_buf->end()); }
};

bool storage_init(fdb_tsdb_t tsdb);
bool parser_callback(fdb_tsl_t tsl, void* arg);