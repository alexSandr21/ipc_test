#include <iostream>
#include <string>
#include <memory>
#include "service/service.hpp"


int main(int argc, char* argv[]){
    if (argc < 2) {
        std::cerr << "Usage: app producer|consumer\n";
        return 1;
    }

    std::string mode = argv[1];

    if (mode == "producer") {
        if (argc < 3) {
            std::cerr << "Usage: app producer <message_size>\n";
            return 1;
        }
        size_t message_size = std::stoi(argv[2]);
        std::unique_ptr<Producer> producer(new Producer(message_size));
        producer->run();
    }
    else if (mode == "consumer") {
        std::unique_ptr<Consumer> consumer(new Consumer());
        consumer->run();
    }
    else {
        std::cerr << "Unknown mode\n";
    }
}
