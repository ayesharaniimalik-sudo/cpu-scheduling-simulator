// ===========================================================================
// Dataset generator (stand-alone program)
// Writes a CSV file of random processes in the format the simulator loads:
//     pid,arrival,burst,priority
// Uses the same WorkloadGenerator as the main program, so a seed gives the
// same processes as menu option 5.
//
// Compile from the project folder:
//     g++ -std=c++17 -Iinclude data/generator.cpp -o data/generator
// Run:
//     data/generator [count] [seed] [output file]
//     data/generator 1000 42 data/processes_1000.csv      (defaults)
// ===========================================================================
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include "WorkloadGenerator.h"

// Reads a positive whole number from a command-line argument.
static bool readArgument(const char* text, long long& out) {
    std::string s = text;
    if (s.empty() || s.size() > 12) return false;
    long long value = 0;
    for (unsigned int i = 0; i < s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        value = value * 10 + (s[i] - '0');
    }
    out = value;
    return true;
}

int main(int argc, char* argv[]) {
    long long count = 1000;
    long long seed = 42;
    std::string path = "data/processes_1000.csv";

    if (argc > 1 && (!readArgument(argv[1], count) || count < 1 || count > 1000000)) {
        std::cout << "Count must be a whole number from 1 to 1000000.\n";
        return 1;
    }
    if (argc > 2 && !readArgument(argv[2], seed)) {
        std::cout << "Seed must be a whole number.\n";
        return 1;
    }
    if (argc > 3) path = argv[3];

    std::ofstream file(path.c_str());
    if (!file.is_open()) {
        std::cout << "Cannot create " << path << "\n";
        return 1;
    }
    WorkloadGenerator generator((unsigned long long)seed);
    file << "pid,arrival,burst,priority\n";
    for (int pid = 1; pid <= count; pid++) {
        Process p = generator.next(pid);
        file << p.pid << "," << p.arrival << "," << p.burst << "," << p.priority << "\n";
    }
    std::cout << "Wrote " << count << " processes (seed " << seed << ") to " << path << "\n";
    return 0;
}
