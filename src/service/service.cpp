#include "service/service.hpp"

#include "service/common.hpp"
#include "crc32/crc32.hpp"

#include <iostream>
#include <thread>
#include <chrono>


void BaseService::run() {
    std::thread stat_thread = std::thread(&BaseService::stat_worker, this);
    while(!m_stop_flag.load(std::memory_order_acquire)) {
        m_bytes_total.store(_serve() + m_bytes_total.load(), std::memory_order_release);
    }
    if (stat_thread.joinable()) {
        stat_thread.join();
    }
}


void BaseService::stat_worker() {
    auto prev_bytes = m_bytes_total.load(std::memory_order_acquire);
    while(!m_stop_flag.load(std::memory_order_acquire)) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        auto cur_bytes = m_bytes_total.load(std::memory_order_acquire);
        std::cout << ".." << (cur_bytes - prev_bytes) * 8 / 1'000'000 << " mbps.." << std::endl;
        prev_bytes = cur_bytes;
    }
}


Producer::Producer(size_t message_size)
    : m_ring_buffer(kBufferName, kBufferSize, true),
      m_message_size(message_size),
      m_seq_num(0),
      m_generator()
{}

uint64_t Producer::_serve() {
    auto buff = m_ring_buffer.get_write_buff(sizeof(Header));

    Header* header = reinterpret_cast<Header*>(buff);
    header->timestamp = 0;
    header->seq_num = m_seq_num++;
    header->length = m_message_size;

    m_ring_buffer.done_write(sizeof(Header));
    //std::cout << "___ write " << m_seq_num - 1 << std::endl;

    buff = m_ring_buffer.get_write_buff(m_message_size + sizeof(uint32_t));
    
    m_generator.generate(buff, m_message_size);
    uint32_t *checksum = reinterpret_cast<uint32_t*>(buff + m_message_size);
    *checksum = crc32(buff, m_message_size);

    m_ring_buffer.done_write(m_message_size + sizeof(uint32_t));

    return (sizeof(Header) + m_message_size + sizeof(uint32_t));
}

Consumer::Consumer()
    : m_ring_buffer(kBufferName, kBufferSize, false)
{}

uint64_t Consumer::_serve() {
    auto buff = m_ring_buffer.get_read_buff(sizeof(Header));

    Header header = *reinterpret_cast<Header*>(buff);

    m_ring_buffer.done_read(sizeof(Header));

    //std::cout << "___ read " << header.seq_num << std::endl;

    auto data_buff = m_ring_buffer.get_read_buff(header.length + sizeof(uint32_t));

    uint32_t actual_checksum = crc32(data_buff, header.length);
    uint32_t* expected_checksum_ptr = reinterpret_cast<uint32_t*>(data_buff + header.length);
        
    if (actual_checksum != *expected_checksum_ptr) {
        std::cout << "__ checksum is invalid. actual:" << actual_checksum << ", expected:" << *expected_checksum_ptr << std::endl;
    }

    m_ring_buffer.done_read(header.length + sizeof(uint32_t));
    
    return (sizeof(Header) + header.length + sizeof(uint32_t));
}