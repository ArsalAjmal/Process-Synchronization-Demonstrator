#include "../include/DiningPhilosophers.h"
#include "../include/Supervisor.h"

DiningPhilosophers::DiningPhilosophers() : running(false), supervisor(nullptr) {
    shared_state = new PhilosopherState();
    
    // Initialize fork semaphores
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        forks[i] = new Semaphore(1);
    }
}

DiningPhilosophers::~DiningPhilosophers() {
    stop();
    delete shared_state;
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        delete forks[i];
    }
}

void DiningPhilosophers::start() {
    running = true;
    Logger::log("Dining Philosophers: Starting...");
    
    // Create philosopher threads
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        philosophers.emplace_back(&DiningPhilosophers::philosopherTask, this, i);
    }
}

void DiningPhilosophers::stop() {
    if (running) {
        running = false;
        
        for (auto& t : philosophers) {
            if (t.joinable()) t.join();
        }
        
        philosophers.clear();
        Logger::log("Dining Philosophers: Stopped");
    }
}

void DiningPhilosophers::philosopherTask(int id) {
    while (running) {
        think(id);
        pickupForks(id);
        eat(id);
        putdownForks(id);
    }
}

void DiningPhilosophers::think(int id) {
    state_mutex.lock();
    shared_state->state[id] = PhilosopherState::THINKING;
    state_mutex.unlock();
    
    Logger::log("Philosopher-" + std::to_string(id) + " is thinking");
    sleepMs(rand() % 1000 + 500);
}

void DiningPhilosophers::pickupForks(int id) {
    state_mutex.lock();
    shared_state->state[id] = PhilosopherState::HUNGRY;
    state_mutex.unlock();
    
    Logger::log("Philosopher-" + std::to_string(id) + " is hungry");
    
    int left_fork = id;
    int right_fork = (id + 1) % NUM_PHILOSOPHERS;
    
    // Pick up forks in order to prevent deadlock (asymmetric solution)
    if (id % 2 == 0) {
        forks[left_fork]->wait();
        Logger::log("Philosopher-" + std::to_string(id) + " picked up left fork " + 
                   std::to_string(left_fork));
        sleepMs(50); // Small delay to increase chance of demonstrating synchronization
        forks[right_fork]->wait();
        Logger::log("Philosopher-" + std::to_string(id) + " picked up right fork " + 
                   std::to_string(right_fork));
    } else {
        forks[right_fork]->wait();
        Logger::log("Philosopher-" + std::to_string(id) + " picked up right fork " + 
                   std::to_string(right_fork));
        sleepMs(50);
        forks[left_fork]->wait();
        Logger::log("Philosopher-" + std::to_string(id) + " picked up left fork " + 
                   std::to_string(left_fork));
    }
}

void DiningPhilosophers::eat(int id) {
    state_mutex.lock();
    shared_state->state[id] = PhilosopherState::EATING;
    shared_state->meals_eaten[id]++;
    shared_state->last_meal_time[id] = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    state_mutex.unlock();
    
    Logger::log("Philosopher-" + std::to_string(id) + " is eating (meal #" + 
               std::to_string(shared_state->meals_eaten[id].load()) + ")");
    sleepMs(rand() % 800 + 400);
}

void DiningPhilosophers::putdownForks(int id) {
    int left_fork = id;
    int right_fork = (id + 1) % NUM_PHILOSOPHERS;
    
    forks[left_fork]->signal();
    forks[right_fork]->signal();
    
    Logger::log("Philosopher-" + std::to_string(id) + " put down forks");
}

bool DiningPhilosophers::checkDeadlock() {
    // Check if all philosophers are hungry (potential deadlock)
    state_mutex.lock();
    int hungry_count = 0;
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        if (shared_state->state[i] == PhilosopherState::HUNGRY) {
            hungry_count++;
        }
    }
    state_mutex.unlock();
    
    return hungry_count == NUM_PHILOSOPHERS;
}

void DiningPhilosophers::detectAndRecover() {
    if (checkDeadlock()) {
        Logger::logDeadlock("All philosophers are hungry - potential deadlock");
        if (supervisor) {
            supervisor->incrementDeadlock();
        }
    }
    
    // Check for starvation
    auto current_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        long long last_meal = shared_state->last_meal_time[i].load();
        if (last_meal > 0 && (current_time - last_meal) > MAX_WAIT_TIME) {
            Logger::logStarvation("Philosopher-" + std::to_string(i) + 
                                " hasn't eaten in " + 
                                std::to_string(current_time - last_meal) + "ms");
            if (supervisor) {
                supervisor->incrementStarvation();
            }
        }
    }
}

void DiningPhilosophers::displayStatus() {
    std::cout << "\n--- Dining Philosophers Status ---" << std::endl;
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        std::string state_str;
        switch (shared_state->state[i]) {
            case PhilosopherState::THINKING: state_str = "THINKING"; break;
            case PhilosopherState::HUNGRY: state_str = "HUNGRY"; break;
            case PhilosopherState::EATING: state_str = "EATING"; break;
        }
        std::cout << "Philosopher-" << i << ": " << state_str 
                  << " | Meals eaten: " << shared_state->meals_eaten[i] << std::endl;
    }
}
