#include "Menu.h"
#include "FileManager.h"
#include "InputHelper.h"
#include "Format.h"
#include "WorkloadGenerator.h"
#include "Tests.h"
#include <iostream>
#include <fstream>

using std::cout;

Menu::Menu() {
    // Load the saved settings and processes from the last session.
    if (FileManager::loadSettings(SETTINGS_FILE, settings)) {
        cout << "Settings loaded from " << SETTINGS_FILE << "\n";
    }
    LoadReport report = FileManager::loadProcesses(PROCESS_FILE, table);
    if (report.opened) {
        cout << report.loaded << " processes loaded from " << PROCESS_FILE << "\n";
        if (report.skipped > 0) cout << report.skipped << " bad lines were skipped.\n";
    } else {
        cout << "No saved processes found (" << PROCESS_FILE << "). "
             << "Use option 1, 5 or 6 to add processes.\n";
    }
}

void Menu::printMainMenu() const {
    cout << "\n================ CPU SCHEDULING SIMULATOR ================\n"
         << " Processes in table: " << table.size() << "\n"
         << "----------------------------------------------------------\n"
         << "  1. Add a process              2. Delete a process (PID)\n"
         << "  3. Search process by PID      4. Display all processes\n"
         << "  5. Generate random workload   6. Load processes from file\n"
         << "  7. Save processes to file     8. Run FCFS\n"
         << "  9. Run Round Robin           10. Run Shortest Job First\n"
         << " 11. Run Priority with aging   12. Run Multilevel Feedback Queue\n"
         << " 13. Compare all algorithms    14. Settings\n"
         << " 15. Clear all processes       16. Run built-in test cases\n"
         << "  0. Save and exit\n"
         << "==========================================================\n";
}

void Menu::run() {
    while (true) {
        printMainMenu();
        long long choice;
        if (!readNumber("Enter your choice: ", 0, 16, choice)) break;   // input ended
        switch (choice) {
            case 1: addProcess(); break;
            case 2: deleteProcess(); break;
            case 3: searchProcess(); break;
            case 4: displayProcesses(); break;
            case 5: generateWorkload(); break;
            case 6: loadFromFile(); break;
            case 7: saveToFile(); break;
            case 8: runOneAlgorithm(0); break;
            case 9: runOneAlgorithm(1); break;
            case 10: runOneAlgorithm(2); break;
            case 11: runOneAlgorithm(4); break;
            case 12: runOneAlgorithm(5); break;
            case 13: compareAll(); break;
            case 14: changeSettings(); break;
            case 15: clearAll(); break;
            case 16: runTests(); break;
        }
        if (choice == 0 || inputClosed()) break;
    }
    autoSave();
    FileManager::saveSettings(SETTINGS_FILE, settings);
    cout << "\nData saved. Goodbye!\n";
}

void Menu::autoSave() {
    if (!FileManager::saveProcesses(PROCESS_FILE, table)) {
        cout << "  Warning: could not save to " << PROCESS_FILE
             << " (run the program from the project folder that contains 'data').\n";
    }
}

bool Menu::requireProcesses() const {
    if (table.isEmpty()) {
        cout << "  The process table is empty. Add, generate or load processes first.\n";
        return false;
    }
    return true;
}

// ----------------------------------------------------------------- 1
void Menu::addProcess() {
    cout << "\n--- Add a process ---\n";
    long long pid, arrival, burst, priority;
    while (true) {
        if (!readNumber("PID (1-" + std::to_string(ProcessTable::MAX_PID) + "): ", 1, ProcessTable::MAX_PID, pid)) return;
        if (table.find((int)pid) == nullptr) break;
        cout << "  PID " << pid << " already exists. Enter a different PID.\n";
    }
    if (!readNumber("Arrival time (0-" + std::to_string(ProcessTable::MAX_ARRIVAL) + "): ", 0, ProcessTable::MAX_ARRIVAL, arrival)) return;
    if (!readNumber("Burst time (1-" + std::to_string(ProcessTable::MAX_BURST) + "): ", 1, ProcessTable::MAX_BURST, burst)) return;
    if (!readNumber("Priority (0 = highest, max " + std::to_string(ProcessTable::MAX_PRIORITY) + "): ", 0, ProcessTable::MAX_PRIORITY, priority)) return;

    std::string error;
    if (table.add(Process((int)pid, arrival, burst, (int)priority), error)) {
        cout << "  Process P" << pid << " added.\n";
        autoSave();
    } else {
        cout << "  Could not add: " << error << "\n";
    }
}

// ----------------------------------------------------------------- 2
void Menu::deleteProcess() {
    cout << "\n--- Delete a process ---\n";
    if (!requireProcesses()) return;
    long long pid;
    if (!readNumber("PID to delete: ", 1, ProcessTable::MAX_PID, pid)) return;
    if (table.remove((int)pid)) {
        cout << "  Process P" << pid << " deleted.\n";
        autoSave();
    } else {
        cout << "  No process with PID " << pid << " exists.\n";
    }
}

// ----------------------------------------------------------------- 3
void Menu::searchProcess() {
    cout << "\n--- Search by PID (hash table lookup) ---\n";
    if (!requireProcesses()) return;
    long long pid;
    if (!readNumber("PID to search: ", 1, ProcessTable::MAX_PID, pid)) return;
    Process* p = table.find((int)pid);
    if (p == nullptr) {
        cout << "  No process with PID " << pid << " exists.\n";
        return;
    }
    cout << "  Found P" << p->pid << ": arrival = " << p->arrival << ", burst = " << p->burst
         << ", priority = " << p->priority << "\n";
    if (p->finishTime >= 0) {
        cout << "  In the last run: start = " << p->startTime << ", finish = " << p->finishTime
             << ", turnaround = " << p->turnaround() << ", waiting = " << p->waiting() << "\n";
    }
}

// ----------------------------------------------------------------- 4
void Menu::displayProcesses() {
    cout << "\n--- Process table (sorted by arrival time) ---\n";
    if (!requireProcesses()) return;
    long long rows = table.size();
    if (table.size() > 20) {
        if (!readNumber("How many rows to show? (0 = all " + std::to_string(table.size()) + "): ",
                        0, table.size(), rows)) return;
        if (rows == 0) rows = table.size();
    }
    cout << padRight("PID", 10) << padLeft("Arrival", 12) << padLeft("Burst", 9) << padLeft("Priority", 10) << "\n"
         << repeatChar('-', 41) << "\n";
    int shown = 0;
    for (ListNode<Process>* n = table.first(); n != nullptr && shown < rows; n = n->next, shown++) {
        const Process& p = n->data;
        cout << padRight("P" + std::to_string(p.pid), 10) << padLeft(std::to_string(p.arrival), 12)
             << padLeft(std::to_string(p.burst), 9) << padLeft(std::to_string(p.priority), 10) << "\n";
    }
    cout << "Showing " << shown << " of " << table.size() << " processes.\n";
}

// ----------------------------------------------------------------- 5
void Menu::generateWorkload() {
    cout << "\n--- Generate random workload ---\n";
    long long count, seed;
    if (!readNumber("Number of processes (1-100000, at least 1000 for the comparison): ", 1, 100000, count)) return;
    if (!readNumber("Random seed (any number 0-999999999, same seed = same data): ", 0, 999999999, seed)) return;
    if (!table.isEmpty()) {
        bool replace;
        if (!readYesNo("This replaces the " + std::to_string(table.size()) + " current processes. Continue?", replace)) return;
        if (!replace) { cout << "  Cancelled.\n"; return; }
    }
    table.clear();
    gantt.clear();
    WorkloadGenerator generator((unsigned long long)seed);
    std::string error;
    for (int pid = 1; pid <= count; pid++) {
        table.add(generator.next(pid), error);
    }
    autoSave();
    cout << "  Generated " << table.size() << " processes and saved them to " << PROCESS_FILE << ".\n";
}

// ----------------------------------------------------------------- 6
void Menu::loadFromFile() {
    cout << "\n--- Load processes from a file ---\n";
    std::string path;
    if (!readText("File path (example: data/processes_1000.csv): ", path, false)) return;

    std::ifstream test(path.c_str());
    if (!test.is_open()) {
        cout << "  Cannot open \"" << path << "\". Check the name and folder.\n";
        return;
    }
    test.close();

    bool replace = true;
    if (!table.isEmpty()) {
        if (!readYesNo("Replace the current processes? (n = add to them)", replace)) return;
    }
    if (replace) {
        table.clear();
        gantt.clear();
    }
    LoadReport report = FileManager::loadProcesses(path, table);
    cout << "  Loaded " << report.loaded << " processes, skipped " << report.skipped << " lines.\n";
    for (int i = 0; i < report.messageCount; i++) cout << "    - " << report.messages[i] << "\n";
    if (report.skipped > report.messageCount) cout << "    - ... and " << report.skipped - report.messageCount << " more\n";
    autoSave();
}

// ----------------------------------------------------------------- 7
void Menu::saveToFile() {
    cout << "\n--- Save processes to a file ---\n";
    std::string path;
    if (!readText("File path (press Enter for " + PROCESS_FILE + "): ", path, true)) return;
    if (path.empty()) path = PROCESS_FILE;
    if (FileManager::saveProcesses(path, table)) {
        cout << "  Saved " << table.size() << " processes to " << path << ".\n";
    } else {
        cout << "  Could not write to \"" << path << "\".\n";
    }
}

// ----------------------------------------------------------------- 8 to 12
void Menu::printResultSummary(const SimResult& r) {
    cout << "Average waiting time    : " << toFixed(r.avgWaiting, 2) << "\n"
         << "Average turnaround time : " << toFixed(r.avgTurnaround, 2) << "\n"
         << "Average response time   : " << toFixed(r.avgResponse, 2) << "\n"
         << "Maximum waiting time    : " << r.maxWaiting << "\n"
         << "Context switches        : " << r.contextSwitches << "\n"
         << "CPU utilisation         : " << toFixed(r.cpuUtilization, 2) << "%\n";
}

void Menu::printResultTable(int maxRows) const {
    cout << padRight("PID", 9) << padLeft("Arrival", 10) << padLeft("Burst", 8) << padLeft("Prio", 6)
         << padLeft("Finish", 10) << padLeft("TAT", 9) << padLeft("WT", 9) << "\n"
         << repeatChar('-', 61) << "\n";
    int shown = 0;
    for (ListNode<Process>* n = table.first(); n != nullptr && shown < maxRows; n = n->next, shown++) {
        const Process& p = n->data;
        cout << padRight("P" + std::to_string(p.pid), 9) << padLeft(std::to_string(p.arrival), 10)
             << padLeft(std::to_string(p.burst), 8) << padLeft(std::to_string(p.priority), 6)
             << padLeft(std::to_string(p.finishTime), 10) << padLeft(std::to_string(p.turnaround()), 9)
             << padLeft(std::to_string(p.waiting()), 9) << "\n";
    }
    if (shown < table.size()) {
        cout << "(" << shown << " of " << table.size() << " rows shown, all rows saved in "
             << RUN_REPORT_FILE << ")\n";
    }
}

void Menu::runOneAlgorithm(int which) {
    std::string name = Scheduler::algorithmName(which, settings);
    cout << "\n=== " << name << " ===\n";
    if (!requireProcesses()) return;

    SimResult r = Scheduler::runAlgorithm(which, table, gantt, settings);
    cout << "\nGantt chart:\n";
    gantt.print(cout, settings.ganttBlocks);
    cout << "\n";
    printResultTable(20);
    cout << "\n";
    printResultSummary(r);
    if (FileManager::saveRunReport(RUN_REPORT_FILE, r, table, gantt)) {
        cout << "Full report saved to " << RUN_REPORT_FILE << "\n";
    }
}

// ----------------------------------------------------------------- 13
void Menu::compareAll() {
    cout << "\n=== Comparison of all algorithms ===\n";
    if (!requireProcesses()) return;
    if (table.size() < 1000) {
        cout << "  Note: the project requires at least 1000 processes for the comparison "
             << "(currently " << table.size() << "). Use option 5 to generate them.\n";
    }
    SimResult results[Scheduler::ALGORITHM_COUNT];
    for (int i = 0; i < Scheduler::ALGORITHM_COUNT; i++) {
        results[i] = Scheduler::runAlgorithm(i, table, gantt, settings);
    }
    cout << "Processes: " << table.size() << "\n\n";
    cout << padRight("Algorithm", 24) << padLeft("Avg WT", 9) << padLeft("Avg TAT", 9)
         << padLeft("Avg RT", 9) << padLeft("Max WT", 8) << padLeft("Switch", 8) << padLeft("CPU%", 7) << "\n"
         << repeatChar('-', 74) << "\n";
    for (int i = 0; i < Scheduler::ALGORITHM_COUNT; i++) {
        const SimResult& r = results[i];
        cout << padRight(r.name, 24) << padLeft(toFixed(r.avgWaiting, 2), 9)
             << padLeft(toFixed(r.avgTurnaround, 2), 9) << padLeft(toFixed(r.avgResponse, 2), 9)
             << padLeft(std::to_string(r.maxWaiting), 8) << padLeft(std::to_string(r.contextSwitches), 8)
             << padLeft(toFixed(r.cpuUtilization, 1), 7) << "\n";
    }

    // Find the best average waiting time and response time.
    int bestWT = 0, bestRT = 0;
    for (int i = 1; i < Scheduler::ALGORITHM_COUNT; i++) {
        if (results[i].avgWaiting < results[bestWT].avgWaiting) bestWT = i;
        if (results[i].avgResponse < results[bestRT].avgResponse) bestRT = i;
    }
    cout << "\nLowest average waiting time : " << results[bestWT].name << "\n"
         << "Lowest average response time: " << results[bestRT].name << "\n";
    if (results[4].maxWaiting < results[3].maxWaiting) {
        cout << "Aging reduced the maximum waiting time of Priority scheduling from "
             << results[3].maxWaiting << " to " << results[4].maxWaiting << ".\n";
    }
    if (FileManager::saveComparison(COMPARISON_TXT_FILE, COMPARISON_CSV_FILE, results,
                                    Scheduler::ALGORITHM_COUNT, table.size())) {
        cout << "Saved to " << COMPARISON_TXT_FILE << " and " << COMPARISON_CSV_FILE << "\n";
    }
}

// ----------------------------------------------------------------- 14
void Menu::changeSettings() {
    while (true) {
        cout << "\n--- Settings ---\n"
             << "  1. Round Robin quantum           : " << settings.rrQuantum << "\n"
             << "  2. Aging interval (0 = off)      : " << settings.agingInterval << "\n"
             << "  3. MLFQ number of levels (3-6)   : " << settings.mlfqLevels << "\n"
             << "  4. MLFQ level-0 quantum          : " << settings.mlfqBaseQuantum
             << "  (levels:";
        for (int l = 0; l < settings.mlfqLevels; l++) {
            if (l == settings.mlfqLevels - 1) cout << " FCFS";
            else cout << " " << ((long long)settings.mlfqBaseQuantum << l);
        }
        cout << ")\n"
             << "  5. MLFQ boost period (0 = off)   : " << settings.boostPeriod << "\n"
             << "  6. Gantt blocks shown in console : " << settings.ganttBlocks << "\n"
             << "  7. Reset to defaults\n"
             << "  0. Back\n";
        long long choice, value;
        if (!readNumber("Choice: ", 0, 7, choice)) return;
        if (choice == 0) break;
        if (choice == 1 && readNumber("New quantum (1-1000): ", 1, 1000, value)) settings.rrQuantum = (int)value;
        if (choice == 2 && readNumber("New aging interval (0-100000): ", 0, 100000, value)) settings.agingInterval = (int)value;
        if (choice == 3 && readNumber("Number of levels (3-6): ", 3, 6, value)) settings.mlfqLevels = (int)value;
        if (choice == 4 && readNumber("Level-0 quantum (1-1000): ", 1, 1000, value)) settings.mlfqBaseQuantum = (int)value;
        if (choice == 5 && readNumber("Boost period (0-1000000): ", 0, 1000000, value)) settings.boostPeriod = (int)value;
        if (choice == 6 && readNumber("Blocks to show (1-1000): ", 1, 1000, value)) settings.ganttBlocks = (int)value;
        if (choice == 7) settings = Settings();
        if (inputClosed()) return;
        FileManager::saveSettings(SETTINGS_FILE, settings);
        cout << "  Saved.\n";
    }
}

// ----------------------------------------------------------------- 15
void Menu::clearAll() {
    if (table.isEmpty()) {
        cout << "  The table is already empty.\n";
        return;
    }
    bool sure;
    if (!readYesNo("Delete all " + std::to_string(table.size()) + " processes?", sure)) return;
    if (!sure) { cout << "  Cancelled.\n"; return; }
    table.clear();
    gantt.clear();
    autoSave();
    cout << "  All processes deleted.\n";
}

// ----------------------------------------------------------------- 16
void Menu::runTests() {
    cout << "\n=== Built-in test cases ===\n";
    int failed = runAllTests(cout);
    std::ofstream file(TEST_RESULTS_FILE.c_str());
    if (file.is_open()) {
        runAllTests(file);
        cout << "Results also saved to " << TEST_RESULTS_FILE << "\n";
    }
    if (failed == 0) cout << "All tests passed.\n";
}
