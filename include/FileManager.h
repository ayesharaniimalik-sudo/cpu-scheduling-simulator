#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <string>
#include "ProcessTable.h"
#include "GanttChart.h"
#include "Settings.h"
#include "Scheduler.h"

// Default file locations (relative to the folder the program is started from).
const std::string PROCESS_FILE = "data/processes.csv";
const std::string SETTINGS_FILE = "data/settings.txt";
const std::string RUN_REPORT_FILE = "data/last_run_report.txt";
const std::string COMPARISON_TXT_FILE = "data/comparison_report.txt";
const std::string COMPARISON_CSV_FILE = "data/comparison.csv";
const std::string TEST_RESULTS_FILE = "data/test_results.txt";

// Summary of loading a process file.
struct LoadReport {
    bool opened;
    int loaded;
    int skipped;
    std::string messages[5];   // first few problems found, for the user
    int messageCount;
    LoadReport() : opened(false), loaded(0), skipped(0), messageCount(0) {}
    void addMessage(const std::string& text) {
        if (messageCount < 5) messages[messageCount++] = text;
    }
};

// ---------------------------------------------------------------------------
// FileManager - reads and writes every file the program uses.
// Process file format (CSV, one process per line):
//     pid,arrival,burst,priority
// The loader also accepts: a header line in any column order, ';' or tab or
// spaces as separators, PIDs written like P12, missing priority (taken as 0),
// blank lines and lines starting with '#'. Bad or duplicate lines are skipped
// and reported, never crashing the program.
// ---------------------------------------------------------------------------
class FileManager {
public:
    static bool saveProcesses(const std::string& path, const ProcessTable& table);
    static LoadReport loadProcesses(const std::string& path, ProcessTable& table);

    static bool saveSettings(const std::string& path, const Settings& s);
    static bool loadSettings(const std::string& path, Settings& s);

    static bool saveRunReport(const std::string& path, const SimResult& result,
                              const ProcessTable& table, const GanttChart& gantt);
    static bool saveComparison(const std::string& txtPath, const std::string& csvPath,
                               const SimResult results[], int count, int processCount);
};

#endif
