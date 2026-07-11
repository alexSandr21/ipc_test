#include "generator/generator.hpp"

#include <cstring>

XorShift32Generator::XorShift32Generator()
    :m_state(0x12345678) 
{}

void XorShift32Generator::generate(uint8_t *buffer, size_t size) {
    size_t i = 0;

    while (i + sizeof(uint32_t) <= size)
    {
        uint32_t value = xorshift32();
        std::memcpy(buffer + i, &value, sizeof(value));
        i += sizeof(value);
    }

    while (i < size)
    {
        buffer[i++] = static_cast<uint8_t>(xorshift32());
    }
}

uint32_t XorShift32Generator::xorshift32() {
    m_state ^= m_state << 13;
    m_state ^= m_state >> 17;
    m_state ^= m_state << 5;

    return m_state;
}
