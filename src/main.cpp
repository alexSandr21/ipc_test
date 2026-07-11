#include <iostream>
#include <string>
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
        auto producer = Producer(message_size);
        producer.run();
    }
    else if (mode == "consumer") {
        auto consumer = Consumer();
        consumer.run();
    }
    else {
        std::cerr << "Unknown mode\n";
    }
}
