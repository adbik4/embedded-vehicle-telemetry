#pragma once

#include "App/utilities.hpp"
#include <cstdint>
#include <array>
#include <map>
#include <functional>
#include <cstddef>

#define CMD_SIZE 8

typedef struct {
    std::array<char, CMD_SIZE> keyword;
    std::function<void(void)> handler;
} COMmand_t;

void Dump_CSV_Handler();
void Clear_DB_Handler();

extern const std::map<uint32_t, COMmand_t> cmdlist;