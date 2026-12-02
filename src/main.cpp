// ===========================================================================
// CPU Scheduling Simulator
// CS 216L Data Structures Lab - Project P19
//
// Data structures (all written from scratch, see include/):
//   Singly linked list  - process table and Gantt chart
//   Hash table          - PID -> process lookup
//   Queue               - FCFS and the MLFQ levels
//   Circular queue      - Round Robin
//   Min-heap            - SJF and Priority scheduling
//
// Compile (from the project folder):
//   g++ -std=c++17 -Wall -Iinclude src/*.cpp -o scheduler
// Run from the project folder so the program finds the data/ folder.
// ===========================================================================
#include "Menu.h"

int main() {
    Menu menu;
    menu.run();
    return 0;
}
