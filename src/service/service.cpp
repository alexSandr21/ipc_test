#include "service/service.hpp"

#include "service/common.hpp"
#include "crc32/crc32.hpp"
#include "utils/utils.hpp"

#include <iostream>
#include <thread>
#include <chrono>
#include <memory>

#include <termios.h>
#include <unistd.h>
#include <signal.h>
#include <sys/signalfd.h>


InputReader::InputReader(BaseService *service)
    : IPollable(EPOLLIN),
      m_service(service) 
{
    termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);

    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
}

int InputReader::get_fd() {
    return STDIN_FILENO;
}

void InputReader::in_action() {
    char c;
    ssize_t n = read(get_fd(), &c, 1);
    if (n != sizeof(char)) {
        throw BaseError("Failed to read input");
    }

    if (c == 'q') {
        m_service->stop();
    } else {
        m_service->pause();
    }
}

SignalHandler::SignalHandler(BaseService *service)
    : IPollable(EPOLLIN),
      m_service(service),
      m_fd(-1)
{
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGTERM);
    sigaddset(&mask, SIGUSR1);

    GUARD_CALL(pthread_sigmask(SIG_BLOCK, &mask, nullptr));
    int fd = -1;
    GUARD_CALL(fd = signalfd(-1, &mask, 0));
    m_fd.reset(fd);
}

int SignalHandler::get_fd() {
    return m_fd.get();
}

void SignalHandler::in_action() {
    signalfd_siginfo fdsi;

    ssize_t n = read(get_fd(), &fdsi, sizeof(fdsi));
    if (n != sizeof(fdsi)) {
        throw BaseError("Failed to read signal info");
    }
    if (fdsi.ssi_signo == SIGUSR1) {
        m_service->pause();
    } else {
        m_service->stop();
    }
}


void BaseService::run() {
    m_loop.register_obj(std::unique_ptr<IPollable>(new InputReader(this)));
    m_loop.register_obj(std::unique_ptr<IPollable>(new SignalHandler(this)));
    std::thread epoll_thread = std::thread(&BaseService::epoll_worker, this);

    std::thread stat_thread = std::thread(&BaseService::stat_worker, this);
    while(!m_stop_flag.load(std::memory_order_acquire)) {
        m_bytes_total.store(_serve() + m_bytes_total.load(), std::memory_order_release);
        while(m_pause_flag.load(std::memory_order_acquire)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
    if (stat_thread.joinable()) {
        stat_thread.join();
    }
    if (epoll_thread.joinable()) {
        epoll_thread.join();
    }
}

void BaseService::stop() {
    m_stop_flag.store(true, std::memory_order_release);
    m_pause_flag.store(false, std::memory_order_release);
    m_loop.stop();
    _stop();
}

void BaseService::pause() {
    auto pause_flag = m_pause_flag.load();
    m_pause_flag.store(!pause_flag, std::memory_order_release);
}

void BaseService::epoll_worker() {
    try {
        m_loop.start();
    } catch (const std::exception& ex) {
        std::cerr << "epoll worker failed. ERROR: " << ex.what() << std::endl;
    }
}

void BaseService::stat_worker() {
    try {
        auto prev_bytes = m_bytes_total.load(std::memory_order_acquire);
        while(!m_stop_flag.load(std::memory_order_acquire)) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            auto cur_bytes = m_bytes_total.load(std::memory_order_acquire);
            auto pause = m_pause_flag.load(std::memory_order_acquire);
            std::cout << ".." << (cur_bytes - prev_bytes) * 8 / 1'000'000 << " mbps..";
            if (pause) {
                std::cout << " PAUSE";
            }
            std::cout << std::endl;
            prev_bytes = cur_bytes;
        }
    } catch (const std::exception& ex) {
        std::cerr << "stat worker failed. ERROR: " << ex.what() << std::endl;
    }
}

Producer::Producer(size_t message_size)
    : m_ring_buffer(kBufferName, kBufferSize, true),
      m_message_size(message_size),
      m_seq_num(0),
      m_generator()
{}

uint64_t Producer::_serve() {
    try {
        auto buff = m_ring_buffer.get_write_buff(sizeof(Header));

        Header* header = reinterpret_cast<Header*>(buff);
        header->timestamp = timestamp_ms();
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
    } catch (const StopRingBufferError&) {
        return 0;
    }
}

void Producer::_stop() {
    m_ring_buffer.stop();
}

Consumer::Consumer()
    : m_ring_buffer(kBufferName, kBufferSize, false),
      m_next_seq_num(0)
{}

uint64_t Consumer::_serve() {
    try {
        auto buff = m_ring_buffer.get_read_buff(sizeof(Header));

        Header header = *reinterpret_cast<Header*>(buff);

        if (header.seq_num != m_next_seq_num) {
            std::cout << "__ seq_num is invalid. actual:" << header.seq_num << ", expected:" << m_next_seq_num << std::endl;    
        }
        m_next_seq_num = header.seq_num + 1;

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
    } catch (const StopRingBufferError&) {
        return 0;
    }
}

void Consumer::_stop() {
    m_ring_buffer.stop();
}
