#include <iostream>
#include <thread>      
#include <semaphore.h> 
#include <cstdlib>
#include <chrono>
using namespace std;

// ----------------- BUFFER CONFIGURATION -----------------
const int BUFFER_SIZE = 5;   
int Buffer[BUFFER_SIZE];     // Shared buffer
int in = 0, out = 0;         // Buffer index pointers

// ----------------- SEMAPHORES -----------------
sem_t Empty;   // Counts empty slots in buffer
sem_t Full;    // Counts filled slots in buffer
sem_t Mutex;   // Ensures mutual exclusion while accessing buffer

// ----------------- ADD ITEM TO BUFFER -----------------
void add(int item) {
    Buffer[in] = item;                     // Place item in buffer
    in = (in + 1) % BUFFER_SIZE;           
    cout << "Produced: " << item << endl;
}

// ----------------- REMOVE ITEM FROM BUFFER -----------------
int remove_item() {
    int item = Buffer[out];                // Take item from buffer
    out = (out + 1) % BUFFER_SIZE;         
    cout << "Consumed: " << item << endl;
    return item;
}

// ----------------- PRODUCER FUNCTION -----------------
void Producer() {
    int cnt = 5;  
    while (cnt) {
        int item = rand() % 100;  

        // ----- WAIT (P operation) -----
        // sem_wait decreases the semaphore value by 1
        // If value becomes < 0, producer waits (blocked)

        sem_wait(&Empty);   // Wait until there is an empty slot (Empty--)

        sem_wait(&Mutex);   // Lock critical section → only ONE thread at a time

        add(item);          // Add produced item to buffer (C.S)

        // ----- SIGNAL (V operation) -----
        // sem_post increases the semaphore value by 1

        sem_post(&Mutex);   // Unlock critical section (Mutex++)
        sem_post(&Full);    // Signal that one item is produced (Full++)

        cnt--;
        this_thread::sleep_for(chrono::milliseconds(200)); 
    }
}

// ----------------- CONSUMER FUNCTION -----------------
void Consumer() {
    int cnt = 5;  
    while (cnt) {
        sem_wait(&Full);    // Wait until there is at least one filled slot (Full--)
        sem_wait(&Mutex);   // Lock critical section

        remove_item();      // Remove item from buffer (C.S)

        sem_post(&Mutex);   // Unlock critical section (Mutex++)
        sem_post(&Empty);   // Signal that one slot is free now (Empty++)

        cnt--;
        this_thread::sleep_for(chrono::milliseconds(300)); 
    }
}


int main() {
    // -------- SEMAPHORE INITIALIZATION --------
    sem_init(&Empty, 0, BUFFER_SIZE);  // Initially, buffer has all empty slots
    sem_init(&Full, 0, 0);            // Initially, no items in buffer
    sem_init(&Mutex, 0, 1);          // Mutex = 1 → binary semaphore for locking

    // -------- THREAD CREATION --------
    thread prod(Producer);  // → Creates producer thread
    thread cons(Consumer);  // → Creates consumer thread

    // -------- THREAD SYNCHRONIZATION --------
    prod.join(); // join() → Main thread waits until producer & consumer threads finish
    cons.join(); 

    sem_destroy(&Empty);
    sem_destroy(&Full);
    sem_destroy(&Mutex);

    cout << "\nProduction & Consumption Completed!\n";
    return 0;
}

    /*
    -------------------- EXPLANATION --------------------
    We have 3 semaphores:

    1. Empty → Counts how many EMPTY slots are available in the buffer.
    - If Empty > 0 → Producer can add an item.
    - If Empty == 0 → Producer waits because the buffer is full.
    - Producer calls wait(Empty) before adding an item.
    - After adding an item, Producer calls signal(Full) to notify Consumer.

    2. Full → Counts how many FULL slots are available (items ready to consume).
    - If Full > 0 → Consumer can consume an item.
    - If Full == 0 → Consumer waits because buffer is empty.
    - Consumer calls wait(Full) before taking an item.
    - After consuming, Consumer calls signal(Empty) to notify Producer.

    3. Mutex → Binary semaphore used as a LOCK.
    - Ensures that only ONE thread (Producer or Consumer) modifies the buffer at a time.
    - Prevents race conditions.
    - Before accessing the buffer, threads call wait(Mutex).
    - After finishing, they call signal(Mutex).

    -------------------- PRODUCER'S STEPS --------------------
    1. Wait if buffer is full → wait(Empty)
    2. Lock buffer → wait(Mutex)
    3. Add item into buffer
    4. Unlock buffer → signal(Mutex)
    5. Notify consumer → signal(Full)

    -------------------- CONSUMER'S STEPS --------------------
    1. Wait if buffer is empty → wait(Full)
    2. Lock buffer → wait(Mutex)
    3. Remove item from buffer
    4. Unlock buffer → signal(Mutex)
    5. Notify producer → signal(Empty)
*/