#include "graph_delta.h"

#include <cstddef>
#include <cstdint>

uint32_t graph_delta::prefetcher_cache_operate(
    champsim::address addr,
    champsim::address ip,
    uint8_t cache_hit,
    bool useful_prefetch,
    access_type type,
    uint32_t metadata_in)
{
    (void)cache_hit;
    (void)useful_prefetch;
    (void)type;

    const champsim::block_number current_block{addr};

    const std::size_t index =
        static_cast<std::size_t>(ip.to<uint64_t>() % TABLE_SIZE);

    tracker_entry& item = table[index];

    if (item.valid && item.ip == ip) {

        const auto delta =
            champsim::offset(item.last_block, current_block);

        if (delta != champsim::block_number::difference_type{0}) {

            if (delta == item.last_delta) {
                item.confidence++;
            } else {
                item.confidence = 0;
            }

            item.last_delta = delta;

            // Prefetch only after observing a repeated delta.
            if (item.confidence >= 1) {

                const champsim::address predicted_address{
                    current_block + delta};

                // Avoid crossing a page boundary.
                if (champsim::page_number{predicted_address}
                    == champsim::page_number{addr}) {

                    prefetch_line(predicted_address, true, metadata_in);
                }
            }
        }

    } else {

        item.ip = ip;
        item.last_delta =
            champsim::block_number::difference_type{0};
        item.confidence = 0;
        item.valid = false;
    }

    item.last_block = current_block;
    item.valid = true;

    return metadata_in;
}

uint32_t graph_delta::prefetcher_cache_fill(
    champsim::address addr,
    long set,
    long way,
    uint8_t prefetch,
    champsim::address evicted_addr,
    uint32_t metadata_in)
{
    (void)addr;
    (void)set;
    (void)way;
    (void)prefetch;
    (void)evicted_addr;

    return metadata_in;
}
