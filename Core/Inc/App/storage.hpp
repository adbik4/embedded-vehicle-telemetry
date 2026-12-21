#pragma once

#include "settings.h"
#include <flashdb.h>
#include <etl/string.h>

class IterationContext {
public:
    etl::string<CSV_CHUNK_SIZE>* out_buf;
    fdb_tsdb_t db;
    fdb_time_t last_timestamp;
    fdb_time_t end_timestamp;
    fdb_time_t last_seen_timestamp;
    bool iteration_progress;
    bool buffer_interrupted;
    bool finished;

    IterationContext(etl::string<CSV_CHUNK_SIZE>* out_buf, fdb_tsdb_t db);

    void clear_chunk() { out_buf->erase(out_buf->begin(), out_buf->end()); }
    void begin_iteration() {
        iteration_progress = false;
        buffer_interrupted = false;
    }
};

extern struct fdb_tsdb tsdb_user1;
extern struct fdb_tsdb tsdb_user2;

bool storage_init();
bool parser_callback(fdb_tsl_t tsl, void* arg);