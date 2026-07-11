#include "ring_buffer/ring_buffer.hpp"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <iostream>

#include "utils/utils.hpp"
#include "errors/errors.hpp"

RingBuffer::RingBuffer(const char* buffer_name, size_t buffer_size, bool create) {
    size_t full_buffer_size = sizeof(SharedBufferHeader) + buffer_size;
    int fd = -1;
    if (create) {
        GUARD_CALL(fd = shm_open(buffer_name, O_CREAT | O_RDWR, 0666));
        GUARD_CALL(ftruncate(fd, full_buffer_size));
    } else {
        GUARD_CALL(fd = shm_open(buffer_name, O_RDWR, 0666));
    }
    auto fd_guard = FdGuard(fd);
    void* ptr = mmap(nullptr,
                    full_buffer_size,
                    PROT_READ | PROT_WRITE,
                    MAP_SHARED,
                    fd,
                    0);
    if (ptr == MAP_FAILED) {
        throw BaseError("Failed to map shared memory");
    }
    if (create) {
        auto* shm = new (ptr) SharedBufferHeader{};
        sem_init(&shm->full_sem, 1, 0);
        sem_init(&shm->empty_sem, 1, 0);
    }
    m_buffer_header = static_cast<SharedBufferHeader*>(ptr);
    m_buffer = static_cast<std::uint8_t*>(ptr) + sizeof(SharedBufferHeader);
    m_buffer_size = buffer_size;
}

uint8_t* RingBuffer::get_write_buff(size_t size) {
    if (m_buffer_header->head + size > m_buffer_size) {
        m_buffer_header->head.store(0, std::memory_order_release);
        m_buffer_header->write_page.store(!m_buffer_header->write_page.load(), std::memory_order_release);
    }
    auto head = m_buffer_header->head.load();
    while(m_buffer_header->write_page != m_buffer_header->read_page.load(std::memory_order_acquire)
         && head + size >= m_buffer_header->tail.load(std::memory_order_acquire)) {
        sem_wait(&m_buffer_header->full_sem);
        if(m_stop_flag.load(std::memory_order_acquire)) {
            throw StopRingBufferError("Stop ring buffer");
        }
    }
    return m_buffer + head;
}

void RingBuffer::done_write(size_t size) {
    auto head = m_buffer_header->head.load();
    m_buffer_header->head.store(head + size, std::memory_order_release);
    sem_post(&m_buffer_header->empty_sem);
}

uint8_t* RingBuffer::get_read_buff(size_t size) {
    if (m_buffer_header->tail + size > m_buffer_size) {
        m_buffer_header->tail.store(0, std::memory_order_release);
        m_buffer_header->read_page.store(!m_buffer_header->read_page.load(), std::memory_order_release);
    }
    auto tail = m_buffer_header->tail.load();
    while(tail + size >= m_buffer_header->head.load(std::memory_order_acquire)
          && m_buffer_header->write_page.load(std::memory_order_acquire) == m_buffer_header->read_page) {
        sem_wait(&m_buffer_header->empty_sem);
        if(m_stop_flag.load(std::memory_order_acquire)) {
            throw StopRingBufferError("Stop ring buffer");
        }
    }
    return m_buffer + m_buffer_header->tail;
}

void RingBuffer::done_read(size_t size) {
    auto tail = m_buffer_header->tail.load();
    m_buffer_header->tail.store(tail + size, std::memory_order_release);
    sem_post(&m_buffer_header->full_sem);
}

void RingBuffer::stop() {
    m_stop_flag.store(true, std::memory_order_release);
    sem_post(&m_buffer_header->full_sem);
    sem_post(&m_buffer_header->empty_sem);
}
