#ifndef ERRORS_HPP
#define ERRORS_HPP

#include <exception>
#include <string>

class BaseError: public std::exception
{
private:
    std::string what_message;
public:
    BaseError(const std::string& message)
        : what_message(message)
    {}
    const char* what() const noexcept override{
        return what_message.c_str();
    }
};

class ParseError: public BaseError
{
public:
    ParseError(const std::string& message)
        : BaseError(message)
    {}
};

class StopPollError: public BaseError
{
public:
    StopPollError(const std::string& message)
        : BaseError(message)
    {}
};

class StopRingBufferError: public BaseError
{
public:
    StopRingBufferError(const std::string& message)
        : BaseError(message)
    {}
};


#endif // ERRORS_HPP
