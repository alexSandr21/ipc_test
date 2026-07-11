#ifndef GENERATOR_HPP
#define GENERATOR_HPP

#include <stdint.h>
#include <cstddef>

class XorShift32Generator {
public:
    explicit XorShift32Generator();
    void generate(uint8_t *buffer, size_t size);
private:
    uint32_t xorshift32();
private:
    uint32_t m_state;
};

#endif // GENERATOR_HPP