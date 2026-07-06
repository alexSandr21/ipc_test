#include "poll/poll_loop.hpp"

#include <sys/eventfd.h>

PollLoop::PollLoop()
    :m_poll_fd(epoll_create1(0)),
     m_stop_ev_fdt(eventfd(0, 0))
{
    GUARD_CALL(m_poll_fd.get());
    GUARD_CALL(m_stop_ev_fdt);
    register_obj(std::unique_ptr<IPollable>(new StopEvent(m_stop_ev_fdt)));
}

void PollLoop::register_obj(std::unique_ptr<IPollable> obj)
{
    struct epoll_event ev= {};
    ev.data.fd = obj->get_fd();
    ev.events = obj->get_events();
    GUARD_CALL(epoll_ctl(m_poll_fd.get(), EPOLL_CTL_ADD, obj->get_fd(), &ev));
    m_obj_map.insert(std::make_pair(obj->get_fd(), std::move(obj)));
}

void PollLoop::start()
{
    try{
        for(;;) {
            struct epoll_event ev = {};
            GUARD_CALL(epoll_wait(m_poll_fd.get(), &ev, 1, -1));
            auto & obj = m_obj_map.at(ev.data.fd);
            if(ev.events & EPOLLERR) {
                auto iter = m_obj_map.find(ev.data.fd);
                if(iter!=m_obj_map.end()){
                    GUARD_CALL(epoll_ctl(m_poll_fd.get(), EPOLL_CTL_DEL, obj->get_fd(), &ev));
                    m_obj_map.erase(iter);
                }
                continue;
            }
            if(ev.events & EPOLLIN)
            {
                obj->in_action();
            }
        }
    } catch(const StopPollError&) {
        return;
    }
}

void PollLoop::stop()
{
    GUARD_CALL(eventfd_write(m_stop_ev_fdt, 15));
}
