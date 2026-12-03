#ifndef PREFETCHER_GRAPH_DELTA_H
#define PREFETCHER_GRAPH_DELTA_H

#include <array>
#include <cstdint>

#include "address.h"
#include "modules.h"

struct graph_delta : public champsim::modules::prefetcher {

    using prefetcher::prefetcher;

    struct tracker_entry {
        champsim::address ip{};
        champsim::block_number last_block{};
        champsim::block_number::difference_type last_delta{};
        int confidence = 0;
        bool valid = false;
    };

    static constexpr std::size_t TABLE_SIZE = 512;

    std::array<tracker_entry, TABLE_SIZE> table{};

    uint32_t prefetcher_cache_operate(
        champsim::address addr,
        champsim::address ip,
        uint8_t cache_hit,
        bool useful_prefetch,
        access_type type,
        uint32_t metadata_in);

    uint32_t prefetcher_cache_fill(
        champsim::address addr,
        long set,
        long way,
        uint8_t prefetch,
        champsim::address evicted_addr,
        uint32_t metadata_in);
};

#endif
