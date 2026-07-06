#ifndef POLL_LOOP_HPP
#define POLL_LOOP_HPP

#include <memory>
#include <sys/epoll.h>
#include <unistd.h>
#include <map>

#include "errors/errors.hpp"
#include "utils/utils.hpp"

class IPollable {
protected:
    uint32_t m_ev_type;
public:
    IPollable(uint32_t ev_type)
        :m_ev_type(ev_type)
    {}
    virtual ~IPollable()
    {}
    virtual int get_fd() = 0;
    uint32_t get_events() {
        return m_ev_type;
    }
    virtual void in_action() {}
};

class StopEvent : public IPollable
{
private:
    FdGuard m_fd;
public:
    StopEvent(int fd)
        :IPollable(EPOLLIN),
         m_fd(fd)
    {}
    
    int get_fd() {
        return m_fd.get();
    }
    
    void in_action() {
        throw StopPollError("Stop PollLoop");
    }
};


class PollLoop
{
private:
    FdGuard m_poll_fd;
    int m_stop_ev_fdt;
    std::map<int, std::unique_ptr<IPollable>> m_obj_map;
public:
    explicit PollLoop();
    PollLoop(const PollLoop& copy) = delete;
    PollLoop operator = (const PollLoop& copy) = delete;
    void register_obj(std::unique_ptr<IPollable> obj);
    void start();
    void stop();
};

#endif // POLL_LOOP_HPP
