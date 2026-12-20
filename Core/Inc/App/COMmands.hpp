#pragma once

#include <cstdint>
#include <array>
#include <map>
#include <functional>
#include <cstddef>

#define CMD_SIZE 8
#define MAKE_CMD(keyword) []() constexpr {                                                          \
    static_assert(sizeof(keyword) - 1 == CMD_SIZE, "Command keyword length must equal CMD_SIZE");   \
    std::array<char, CMD_SIZE> result{};                                                            \
    for (std::size_t i = 0; i < CMD_SIZE; ++i) {                                                    \
        result[i] = (keyword)[i];                                                                   \
    }                                                                                               \
    return result; }()

typedef struct {
    std::array<char, CMD_SIZE> keyword;
    std::function<void(void)> handler;
} COMmand_t;

void Dump_CSV_Handler();
void Clear_DB_Handler();

extern const std::map<uint32_t, COMmand_t> cmdlist;