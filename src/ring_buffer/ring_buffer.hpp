#ifndef RING_BUFFER_HPP
#define RING_BUFFER_HPP

#include <stdint.h>
#include <cstddef>
#include <atomic>
#include <semaphore.h>

struct SharedBufferHeader {
    std::atomic<uint32_t> head;
    std::atomic<uint32_t> tail;
    std::atomic<bool> read_page;
    std::atomic<bool> write_page;
    sem_t full_sem;
    sem_t empty_sem;
};

class RingBuffer {
public:
    RingBuffer(const char* buffer_name, size_t buffer_size, bool create);

    uint8_t* get_write_buff(size_t size);
    void done_write(size_t size);

    uint8_t* get_read_buff(size_t size);
    void done_read(size_t size);

    void stop();

private:
    SharedBufferHeader *m_buffer_header;
    uint8_t *m_buffer;
    size_t m_buffer_size;
    std::atomic<bool> m_stop_flag;
};

#endif // RING_BUFFER_HPP