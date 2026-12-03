#ifndef MEMORY_DATA_H
#define MEMORY_DATA_H

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdint.h>
#include <string>
#include <unordered_map>
#include <array>

class MEMORY_DATA {
protected:
    std::string init_fname;
    bool compressed = false;

    static constexpr uint64_t SPARSE_PAGE_SIZE = 4096;
    std::unordered_map<uint64_t, std::array<uint8_t, PAGE_SIZE>> pages;

public:
    void set_init_fname(const std::string fname, bool is_compressed);
    void init();

    int64_t read(uint64_t addr, uint8_t size, bool sign);
    void write(uint64_t addr, uint64_t wdata, uint8_t size);

    MEMORY_DATA () { }
};

#endif
