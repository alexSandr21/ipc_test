#ifndef CRC32_HPP
#define CRC32_HPP

#include <stdint.h>
#include <cstddef>

uint32_t crc32(const uint8_t *data, std::size_t size);

#endif // CRC32_HPP