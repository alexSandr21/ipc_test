#ifndef SERVICE_HPP
#define SERVICE_HPP

#include <stdint.h>

#include "ring_buffer/ring_buffer.hpp"
#include "generator/generator.hpp"


class BaseService {
public:
    void run();
protected:
    virtual uint64_t _serve() = 0;
private:
    void stat_worker();
private:
    std::atomic<uint64_t> m_bytes_total;
    std::atomic<bool> m_stop_flag;
};


class Producer: public BaseService {
public:
    Producer(size_t message_size);
protected:
    uint64_t _serve() override;
private:
    RingBuffer m_ring_buffer;
    size_t m_message_size;
    uint32_t m_seq_num;
    XorShift32Generator m_generator;
};


class Consumer: public BaseService {
public:
    Consumer();
protected:
    uint64_t _serve() override;
private:
    RingBuffer m_ring_buffer;
};

#endif // SERVICE_HPP