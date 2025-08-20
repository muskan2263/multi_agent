// server.cpp
// INTENTIONAL MEMORY LEAKS FOR TESTING YOUR AGENT/RAG
// ---------------------------------------------------
// This file simulates a tiny "server" loop and introduces several
// classic leak patterns on purpose. Do NOT use in production.
//
// Build (Linux/macOS):
//   g++ -std=c++17 -O0 -g server.cpp -o server
//   # With AddressSanitizer to catch leaks:
//   g++ -std=c++17 -O0 -g -fsanitize=address -fno-omit-frame-pointer server.cpp -o server_asan
//
// Run:
//   ./server            # press Ctrl+C to stop
//   ./server_asan       # ASAN will report leaks on exit
//
// Check with Valgrind (Linux):
//   valgrind --leak-check=full ./server
//
#include <iostream>
#include <thread>
#include <vector>
#include <string>
#include <chrono>
#include <cstring>   // std::strcpy
#include <cstdlib>   // std::malloc, std::free (but we won't use free() intentionally)

// ---- Leak pattern #1: Heap allocation never freed (new/delete mismatch) ----
struct Request {
    int id;
    std::string payload;
};

// Global container holding raw pointers (never released)
std::vector<int*> g_numbers;  // Leak pattern #2: container of owning raw pointers

// Pretend to "handle" a request but leak memory each time
void handleRequest(const Request& req) {
    // Leak #1: allocate with new, never delete
    char* buf = new char[1024];
    std::strcpy(buf, req.payload.c_str()); // pretend to use it
    // ... do something ...
    // INTENTIONAL: missing delete[] buf;

    // Leak #2: push raw pointer into a global container and never free
    int* p = new int(req.id);
    g_numbers.push_back(p); // ownership never released

    // Leak #3: malloc without free
    void* block = std::malloc(4096);
    (void)block; // do nothing
    // INTENTIONAL: missing std::free(block);
}

// Simulated "server" that produces requests every 50ms
void runServer() {
    int nextId = 1;
    while (true) {
        Request* r = new Request{nextId++, std::string("PING")}; // Leak pattern #3: owning pointer never deleted
        handleRequest(*r);
        // INTENTIONAL: missing delete r;

        // Small sleep to throttle the loop
        std::this_thread::sleep_for(std::chrono::milliseconds(50));

        if (nextId % 1000 == 0) {
            std::cout << "[server] processed " << nextId << " requests...\n";
        }
    }
}

// Optional: another classic leak via "forgotten" singleton buffer
char* globalBuffer() {
    static char* buf = nullptr;
    if (!buf) {
        buf = new char[1 << 20]; // 1MB, never freed (process-lifetime leak)
        std::memset(buf, 0, 1 << 20);
    }
    return buf;
}

int main() {
    std::cout << "[server] starting (intentionally leaky) loop...\n";
    globalBuffer(); // allocate once and keep forever
    try {
        runServer();
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }
    // Program never reaches cleanup; leaks remain on purpose.
    return 0;
}
