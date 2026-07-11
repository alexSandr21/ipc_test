#ifndef COMMON_HPP
#define COMMON_HPP

#include <stdint.h>

const uint32_t kBufferSize = 1024 * 1024;
const char* kBufferName = "/ipc_ring_buffer";

struct Header {
    uint64_t timestamp;
    uint32_t seq_num;
    uint32_t length;
};

#endif // COMMON_HPP