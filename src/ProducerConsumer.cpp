#include "../include/ProducerConsumer.h"

ProducerConsumer::ProducerConsumer() : running(false) {
    shared_buffer = new SharedBuffer();
}

ProducerConsumer::~ProducerConsumer() {
    stop();
    delete shared_buffer;
}

void ProducerConsumer::start() {
    running = true;
    Logger::log("Producer-Consumer: Starting...");
    
    // Create producer threads
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        producers.emplace_back(&ProducerConsumer::producerTask, this, i);
    }
    
    // Create consumer threads
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        consumers.emplace_back(&ProducerConsumer::consumerTask, this, i);
    }
}

void ProducerConsumer::stop() {
    if (running) {
        running = false;
        not_full.notify_all();
        not_empty.notify_all();
        
        for (auto& t : producers) {
            if (t.joinable()) t.join();
        }
        for (auto& t : consumers) {
            if (t.joinable()) t.join();
        }
        
        producers.clear();
        consumers.clear();
        Logger::log("Producer-Consumer: Stopped");
    }
}

void ProducerConsumer::producerTask(int id) {
    while (running) {
        int item = rand() % 100 + 1;
        
        std::unique_lock<std::mutex> lock(buffer_mutex);
        not_full.wait(lock, [this] { return shared_buffer->count < BUFFER_SIZE || !running; });
        
        if (!running) break;
        
        // Simulate paging
        simulatePaging();
        
        shared_buffer->buffer[shared_buffer->in] = item;
        shared_buffer->in = (shared_buffer->in + 1) % BUFFER_SIZE;
        shared_buffer->count++;
        
        Logger::log("Producer-" + std::to_string(id) + " produced item " + 
                   std::to_string(item) + " | Buffer count: " + 
                   std::to_string(shared_buffer->count));
        
        lock.unlock();
        not_empty.notify_one();
        
        sleepMs(rand() % 500 + 200);
    }
}

void ProducerConsumer::consumerTask(int id) {
    while (running) {
        std::unique_lock<std::mutex> lock(buffer_mutex);
        not_empty.wait(lock, [this] { return shared_buffer->count > 0 || !running; });
        
        if (!running) break;
        
        int item = shared_buffer->buffer[shared_buffer->out];
        shared_buffer->out = (shared_buffer->out + 1) % BUFFER_SIZE;
        shared_buffer->count--;
        
        Logger::log("Consumer-" + std::to_string(id) + " consumed item " + 
                   std::to_string(item) + " | Buffer count: " + 
                   std::to_string(shared_buffer->count));
        
        lock.unlock();
        not_full.notify_one();
        
        sleepMs(rand() % 700 + 300);
    }
}

void ProducerConsumer::simulatePaging() {
    // Simulate page fault occasionally
    if (rand() % 10 == 0) {
        shared_buffer->page_faults++;
        Logger::log("Page fault occurred! Total page faults: " + 
                   std::to_string(shared_buffer->page_faults.load()));
        sleepMs(50); // Simulate page loading time
    }
}

void ProducerConsumer::displayStatus() {
    std::cout << "\n--- Producer-Consumer Status ---" << std::endl;
    std::cout << "Buffer Count: " << shared_buffer->count << "/" << BUFFER_SIZE << std::endl;
    std::cout << "Page Faults: " << shared_buffer->page_faults << std::endl;
    std::cout << "Buffer: [";
    for (int i = 0; i < BUFFER_SIZE; i++) {
        std::cout << shared_buffer->buffer[i];
        if (i < BUFFER_SIZE - 1) std::cout << ", ";
    }
    std::cout << "]" << std::endl;
}
