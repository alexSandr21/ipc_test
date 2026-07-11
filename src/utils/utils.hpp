#ifndef UTILS_HPP
#define UTILS_HPP

#include <unistd.h>
#include <stdexcept>
#include <sstream>
#include <chrono>
#include <cstdint>


#define GUARD_COND_CALL_EX_EX(x, mess, exceptionType) \
    if(!(x)) { \
    std::stringstream stream; \
    stream << "Call error: " << #x << " in (" << __FUNCTION__ << ") [" << __FILE__ << ":" << __LINE__ << "], errno = " << errno << " " << mess; \
    throw (exceptionType(stream.str())); \
    }

#define GUARD_COND_CALL_EX(x, mess) GUARD_COND_CALL_EX_EX(x, mess, std::runtime_error)
#define GUARD_COND_CALL(x) GUARD_COND_CALL_EX(x, "")

#define GUARD_CALL(x) GUARD_COND_CALL(((x) != -1))
#define GUARD_CALL_ZERO(x) GUARD_COND_CALL(((x) != 0))

const int MAX_CMD_SIZE = 1024;

class FdGuard {
private:
    int m_fd;
public:
    FdGuard(const FdGuard& copy) = delete;
    FdGuard operator = (const FdGuard& copy) = delete;

    FdGuard(int fd)
        : m_fd(fd)
    {}
    void reset(int fd) {
        if(m_fd != -1) {
            close(m_fd);
        }
        m_fd = fd;
    }
    ~FdGuard() {
        if(m_fd != -1) {
            close(m_fd);
        }
    }
    int get() {
        return m_fd;
    }
};

inline uint64_t timestamp_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

#endif // UTILS_HPP
