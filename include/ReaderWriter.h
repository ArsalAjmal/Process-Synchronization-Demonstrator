#ifndef READER_WRITER_H
#define READER_WRITER_H

#include "Common.h"
#include "SharedMemory.h"

// Forward declaration
class Supervisor;

class ReaderWriter {
private:
    ReaderWriterState* shared_state;
    std::mutex read_mutex;
    std::mutex write_mutex;
    std::atomic<bool> running;
    std::vector<std::thread> readers;
    std::vector<std::thread> writers;
    Supervisor* supervisor;
    
    std::atomic<long long> writer_wait_times[NUM_WRITERS];

    void readerTask(int id);
    void writerTask(int id);

public:
    ReaderWriter();
    ~ReaderWriter();
    
    void start();
    void stop();
    void displayStatus();
    void checkStarvation();
    void setSupervisor(Supervisor* sup) { supervisor = sup; }
};

#endif // READER_WRITER_H
