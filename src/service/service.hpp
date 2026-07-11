#ifndef SERVICE_HPP
#define SERVICE_HPP

#include <stdint.h>

#include "ring_buffer/ring_buffer.hpp"
#include "generator/generator.hpp"
#include "poll/poll_loop.hpp"

class BaseService;

class InputReader: public IPollable {
public:
    InputReader(BaseService *service);
    int get_fd() override;
    void in_action() override;
private:
    BaseService *m_service;
};


class SignalHandler: public IPollable {
public:
    SignalHandler(BaseService *service);
    int get_fd() override;
    void in_action() override;
private:
    BaseService *m_service;
    FdGuard m_fd;
};


class BaseService {
public:
    void run();
    void stop();
    void pause();
protected:
    virtual uint64_t _serve() = 0;
    virtual void _stop() = 0;
private:
    void stat_worker();
    void epoll_worker();
private:
    std::atomic<bool> m_stop_flag;
    std::atomic<bool> m_pause_flag;
    std::atomic<uint64_t> m_bytes_total;
    PollLoop m_loop;
};


class Producer: public BaseService {
public:
    Producer(size_t message_size);
protected:
    uint64_t _serve() override;
    void _stop() override;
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
    void _stop() override;
private:
    RingBuffer m_ring_buffer;
    uint32_t m_next_seq_num;
};

#endif // SERVICE_HPP