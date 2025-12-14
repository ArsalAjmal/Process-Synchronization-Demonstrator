#ifndef PRODUCER_CONSUMER_H
#define PRODUCER_CONSUMER_H

#include "Common.h"
#include "SharedMemory.h"

class ProducerConsumer {
private:
    SharedBuffer* shared_buffer;
    std::mutex buffer_mutex;
    std::condition_variable not_full;
    std::condition_variable not_empty;
    std::atomic<bool> running;
    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;

    void producerTask(int id);
    void consumerTask(int id);
    void simulatePaging();

public:
    ProducerConsumer();
    ~ProducerConsumer();
    
    void start();
    void stop();
    void displayStatus();
};

#endif // PRODUCER_CONSUMER_H
