#include <string>
#include <cstring>
#include <iostream>

#include "ins.h"
#include "memory_data.h"

void MEMORY_DATA::set_init_fname(const std::string fname, bool is_compressed) {
    init_fname = fname;
    compressed = is_compressed;
}

void MEMORY_DATA::init() {
    uint64_t begin_size[8] = {0};
    uint8_t page[1 << 14];
    uint64_t icount = 0;
    FILE *f;

    if (compressed) {
        std::string command = "xz -v -dc " + init_fname + ".xz";
        f = popen(command.c_str(), "r");
    } else {
        f = fopen(init_fname.c_str(), "rb");
    }

    if (f == NULL) {
        printf("Could not open %s\n", init_fname.c_str());
        exit(1);
    }

    while (fread(begin_size, sizeof(begin_size), 1, f) == 1) {
        uint64_t addr = begin_size[0];
        uint64_t page_size = begin_size[1];

        if (page_size != SPARSE_PAGE_SIZE || addr % SPARSE_PAGE_SIZE != 0) {
            printf("Invalid memory page information!\n");

            if (compressed)
                pclose(f);
            else
                fclose(f);

            exit(1);
        }

        if (fread(page, 1, page_size, f) != page_size) {
            printf("Memory Data Error!\n");

            if (compressed)
                pclose(f);
            else
                fclose(f);

            exit(1);
        }

        uint64_t page_number = addr / SPARESE_PAGE_SIZE;

        auto result = pages.try_emplace(page_number);
        memcpy(result.first->second.data(), page, SPARSE_PAGE_SIZE);

        icount++;
    }

    if (compressed)
        pclose(f);
    else
        fclose(f);

    printf("Memory Data Load %lu pages\n", (unsigned long)icount);
}

int64_t MEMORY_DATA::read(uint64_t addr, uint8_t size, bool sign) {
    uint64_t value = 0;

    for (uint8_t i = 0; i < size; i++) {
        uint64_t current_addr = addr + i;
        uint64_t page_number = current_addr / SPARSE_PAGE_SIZE;
        uint64_t offset = current_addr % SPARSE_PAGE_SIZE;

        auto it = pages.find(page_number);

        uint8_t byte_value = 0;

        if (it != pages.end()) {
            byte_value = it->second[offset];
        }

        value |= ((uint64_t)byte_value << (8 * i));
    }

    switch (size) {
        case SIZE_BYTE:
            return sign ? (int8_t)value : (int64_t)value;

        case SIZE_HWORD:
            return sign ? (int16_t)value : (int64_t)value;

        case SIZE_WORD:
            return sign ? (int32_t)value : (int64_t)(uint32_t)value;

        case SIZE_DWORD:
            return (int64_t)value;

        default:
            return 0;
    }
}

void MEMORY_DATA::write(uint64_t addr, uint64_t wdata, uint8_t size) {
    if (size != SIZE_BYTE &&
        size != SIZE_HWORD &&
        size != SIZE_WORD &&
        size != SIZE_DWORD) {

        printf("Memory Write Error! Size = %d\n", size);
        exit(1);
    }

    for (uint8_t i = 0; i < size; i++) {
        uint64_t current_addr = addr + i;
        uint64_t page_number = current_addr / SPARSE_PAGE_SIZE;
        uint64_t offset = current_addr % SPARSE_PAGE_SIZE;

        auto result = pages.try_emplace(page_number);

        result.first->second[offset] =
            (uint8_t)((wdata >> (8 * i)) & 0xff);
    }
}
