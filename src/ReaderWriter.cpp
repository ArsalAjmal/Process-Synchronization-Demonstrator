#include "../include/ReaderWriter.h"
#include "../include/Supervisor.h"

ReaderWriter::ReaderWriter() : running(false), supervisor(nullptr) {
    shared_state = new ReaderWriterState();
    for (int i = 0; i < NUM_WRITERS; i++) {
        writer_wait_times[i] = 0;
    }
}

ReaderWriter::~ReaderWriter() {
    stop();
    delete shared_state;
}

void ReaderWriter::start() {
    running = true;
    Logger::log("Reader-Writer: Starting...");
    
    // Create reader threads
    for (int i = 0; i < NUM_READERS; i++) {
        readers.emplace_back(&ReaderWriter::readerTask, this, i);
    }
    
    // Create writer threads
    for (int i = 0; i < NUM_WRITERS; i++) {
        writers.emplace_back(&ReaderWriter::writerTask, this, i);
    }
}

void ReaderWriter::stop() {
    if (running) {
        running = false;
        
        for (auto& t : readers) {
            if (t.joinable()) t.join();
        }
        for (auto& t : writers) {
            if (t.joinable()) t.join();
        }
        
        readers.clear();
        writers.clear();
        Logger::log("Reader-Writer: Stopped");
    }
}

void ReaderWriter::readerTask(int id) {
    while (running) {
        // Entry section
        read_mutex.lock();
        shared_state->reader_count++;
        if (shared_state->reader_count == 1) {
            write_mutex.lock(); // First reader locks out writers
        }
        read_mutex.unlock();
        
        // Critical section - Reading
        int value = shared_state->data;
        shared_state->total_reads++;
        Logger::log("Reader-" + std::to_string(id) + " reading data: " + 
                   std::to_string(value) + " | Active readers: " + 
                   std::to_string(shared_state->reader_count));
        sleepMs(rand() % 300 + 100);
        
        // Exit section
        read_mutex.lock();
        shared_state->reader_count--;
        if (shared_state->reader_count == 0) {
            write_mutex.unlock(); // Last reader unlocks writers
        }
        read_mutex.unlock();
        
        sleepMs(rand() % 500 + 200);
    }
}

void ReaderWriter::writerTask(int id) {
    while (running) {
        auto wait_start = std::chrono::steady_clock::now();
        
        // Entry section
        write_mutex.lock();
        
        auto wait_end = std::chrono::steady_clock::now();
        auto wait_duration = std::chrono::duration_cast<std::chrono::milliseconds>(
            wait_end - wait_start).count();
        writer_wait_times[id] = wait_duration;
        
        // Critical section - Writing
        shared_state->data = rand() % 1000;
        shared_state->total_writes++;
        Logger::log("Writer-" + std::to_string(id) + " writing data: " + 
                   std::to_string(shared_state->data) + 
                   " | Wait time: " + std::to_string(wait_duration) + "ms");
        sleepMs(rand() % 400 + 200);
        
        // Exit section
        write_mutex.unlock();
        
        sleepMs(rand() % 800 + 400);
    }
}

void ReaderWriter::checkStarvation() {
    for (int i = 0; i < NUM_WRITERS; i++) {
        if (writer_wait_times[i] > MAX_WAIT_TIME) {
            Logger::logStarvation("Writer-" + std::to_string(i) + 
                                " waiting for " + std::to_string(writer_wait_times[i]) + "ms");
            if (supervisor) {
                supervisor->incrementStarvation();
            }
        }
    }
}

void ReaderWriter::displayStatus() {
    std::cout << "\n--- Reader-Writer Status ---" << std::endl;
    std::cout << "Current Data: " << shared_state->data << std::endl;
    std::cout << "Active Readers: " << shared_state->reader_count << std::endl;
    std::cout << "Total Reads: " << shared_state->total_reads << std::endl;
    std::cout << "Total Writes: " << shared_state->total_writes << std::endl;
}
