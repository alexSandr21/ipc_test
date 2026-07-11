#ifndef SERVICE_HPP
#define SERVICE_HPP

#include <stdint.h>

#include "ring_buffer/ring_buffer.hpp"

class Producer {
public:
    Producer(size_t message_size);
    void run();
private:
    RingBuffer m_ring_buffer;
    size_t m_message_size;
    uint32_t m_seq_num;
};


class Consumer {
public:
    Consumer();
    void run();
private:
    void stat_worker();

    RingBuffer m_ring_buffer;
    std::atomic<uint64_t> m_bytes_read;
};

#endif // SERVICE_HPP