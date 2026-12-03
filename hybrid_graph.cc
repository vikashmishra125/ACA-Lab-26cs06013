#include "hybrid_graph.h"

#include <cstddef>
#include <cstdint>

uint32_t hybrid_graph::prefetcher_cache_operate(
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

  // Convert the current address to a cache-block address.
  const champsim::block_number current_block{addr};

  // --------------------------------------------------
  // Spatial component: prefetch the next cache block.
  // --------------------------------------------------
  champsim::address spatial_address{
      current_block + champsim::block_number::difference_type{1}};

  prefetch_line(spatial_address, true, metadata_in);

  // --------------------------------------------------
  // Temporal component: learn repeated access strides.
  // --------------------------------------------------

  // Use the instruction pointer to select a history entry.
  const std::size_t index =
      static_cast<std::size_t>(ip.to<uint64_t>() % TABLE_SIZE);

  tracker_entry& item = table[index];

  // If this entry belongs to the same instruction,
  // calculate the stride from its previous access.
  if (item.valid && item.ip == ip) {
    const auto observed_stride = champsim::offset(item.last_block, current_block);

    // Predict only when the same nonzero stride repeats.
    if (observed_stride != champsim::block_number::difference_type{0}
        && observed_stride == item.last_stride) {
      const champsim::address predicted_address{
          current_block + observed_stride};

      // Keep the prediction within the current page.
      if (champsim::page_number{predicted_address}
          == champsim::page_number{addr}) {
        prefetch_line(predicted_address, true, metadata_in);
      }
    }

    if (observed_stride != champsim::block_number::difference_type{0}) {
      item.last_stride = observed_stride;
    }
  } else {
    // A different instruction has replaced this table entry.
    item.ip = ip;
    item.last_stride = champsim::block_number::difference_type{0};
    item.valid = false;
  }

  // Save the current access for the next observation.
  item.last_block = current_block;
  item.valid = true;

  return metadata_in;
}

uint32_t hybrid_graph::prefetcher_cache_fill(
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
