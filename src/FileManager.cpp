#include "FileManager.h"
#include "InputHelper.h"
#include "Format.h"
#include <fstream>

// ---------------------------------------------------------------------------
// Helpers for reading CSV lines
// ---------------------------------------------------------------------------

// Splits a line into fields. ',' ';' and tab separate fields (an empty field
// between two commas counts). If none of them appear, spaces separate fields.
// Returns the number of fields found (at most maxFields).
static int splitFields(const std::string& line, std::string fields[], int maxFields) {
    bool hasDelimiter = false;
    for (unsigned int i = 0; i < line.size(); i++) {
        if (line[i] == ',' || line[i] == ';' || line[i] == '\t') { hasDelimiter = true; break; }
    }
    int count = 0;
    std::string current = "";
    if (hasDelimiter) {
        for (unsigned int i = 0; i <= line.size(); i++) {
            if (i == line.size() || line[i] == ',' || line[i] == ';' || line[i] == '\t') {
                if (count < maxFields) fields[count] = trim(current);
                count++;
                current = "";
            } else {
                current += line[i];
            }
        }
    } else {
        for (unsigned int i = 0; i <= line.size(); i++) {
            if (i == line.size() || line[i] == ' ') {
                if (!current.empty()) {
                    if (count < maxFields) fields[count] = current;
                    count++;
                    current = "";
                }
            } else {
                current += line[i];
            }
        }
    }
    return count < maxFields ? count : maxFields;
}

// A PID may be written as "12" or "P12".
static bool parsePid(const std::string& text, long long& out) {
    std::string s = trim(text);
    if (!s.empty() && (s[0] == 'P' || s[0] == 'p')) s = s.substr(1);
    return parseNumber(s, out);
}

// Tries to read a header line such as "Process ID, Burst, Arrival Time, Priority"
// and find which column holds which value. Returns false if this is not a header.
static bool readHeader(std::string fields[], int count, int column[4]) {
    long long dummy;
    if (count == 0 || parsePid(fields[0], dummy)) return false;   // starts with a number: data line
    for (int k = 0; k < 4; k++) column[k] = -1;
    for (int i = 0; i < count; i++) {
        std::string f = toLowerCase(fields[i]);
        if (f.find("arr") != std::string::npos || f == "at") column[1] = i;
        else if (f.find("burst") != std::string::npos || f == "bt" || f.find("cpu") != std::string::npos
                 || f.find("service") != std::string::npos || f.find("exec") != std::string::npos) column[2] = i;
        else if (f.find("prio") != std::string::npos) column[3] = i;
        else if (f.find("id") != std::string::npos || f.find("process") != std::string::npos
                 || f == "p" || f == "name") column[0] = i;
    }
    // Columns not named in the header keep the default order.
    int defaults[4] = {0, 1, 2, 3};
    for (int k = 0; k < 4; k++) if (column[k] == -1 && k < 3) column[k] = defaults[k];
    return true;
}

// ---------------------------------------------------------------------------
// Processes
// ---------------------------------------------------------------------------
bool FileManager::saveProcesses(const std::string& path, const ProcessTable& table) {
    std::ofstream file(path.c_str());
    if (!file.is_open()) return false;
    file << "pid,arrival,burst,priority\n";
    for (ListNode<Process>* n = table.first(); n != nullptr; n = n->next) {
        const Process& p = n->data;
        file << p.pid << "," << p.arrival << "," << p.burst << "," << p.priority << "\n";
    }
    return file.good();
}

LoadReport FileManager::loadProcesses(const std::string& path, ProcessTable& table) {
    LoadReport report;
    std::ifstream file(path.c_str());
    if (!file.is_open()) return report;
    report.opened = true;

    const int MAX_FIELDS = 10;
    std::string fields[MAX_FIELDS];
    int column[4] = {0, 1, 2, 3};      // pid, arrival, burst, priority (priority optional)
    bool headerAllowed = true;          // only the first data line may be a header
    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line)) {
        lineNumber++;
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        int count = splitFields(line, fields, MAX_FIELDS);
        if (headerAllowed) {
            headerAllowed = false;
            if (readHeader(fields, count, column)) continue;
        }

        std::string where = "line " + std::to_string(lineNumber) + ": ";
        long long values[4] = {0, 0, 0, 0};
        bool ok = true;
        for (int k = 0; k < 4 && ok; k++) {
            int c = column[k];
            if (k == 3 && (c == -1 || c >= count)) { values[3] = 0; continue; }   // no priority -> 0
            if (c >= count || fields[c].empty()) {
                report.addMessage(where + "missing value");
                ok = false;
            } else if (!(k == 0 ? parsePid(fields[c], values[k]) : parseNumber(fields[c], values[k]))) {
                report.addMessage(where + "\"" + fields[c] + "\" is not a whole number");
                ok = false;
            }
        }
        if (ok && (values[0] > ProcessTable::MAX_PID || values[3] > ProcessTable::MAX_PRIORITY
                   || values[0] < 0 || values[3] < 0)) {
            report.addMessage(where + "value out of range");
            ok = false;
        }
        if (ok) {
            std::string error;
            Process p((int)values[0], values[1], values[2], (int)values[3]);
            if (!table.add(p, error)) {
                report.addMessage(where + error);
                ok = false;
            }
        }
        if (ok) report.loaded++;
        else report.skipped++;
    }
    return report;
}

// ---------------------------------------------------------------------------
// Settings (key=value lines)
// ---------------------------------------------------------------------------
bool FileManager::saveSettings(const std::string& path, const Settings& s) {
    std::ofstream file(path.c_str());
    if (!file.is_open()) return false;
    file << "rr_quantum=" << s.rrQuantum << "\n"
         << "aging_interval=" << s.agingInterval << "\n"
         << "mlfq_levels=" << s.mlfqLevels << "\n"
         << "mlfq_base_quantum=" << s.mlfqBaseQuantum << "\n"
         << "boost_period=" << s.boostPeriod << "\n"
         << "gantt_blocks=" << s.ganttBlocks << "\n";
    return file.good();
}

bool FileManager::loadSettings(const std::string& path, Settings& s) {
    std::ifstream file(path.c_str());
    if (!file.is_open()) return false;
    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        std::string::size_type eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = trim(line.substr(0, eq));
        long long value;
        if (!parseNumber(line.substr(eq + 1), value)) continue;   // ignore broken lines
        // Only accept values inside the same ranges the settings menu allows.
        if (key == "rr_quantum" && value >= 1 && value <= 1000) s.rrQuantum = (int)value;
        else if (key == "aging_interval" && value >= 0 && value <= 100000) s.agingInterval = (int)value;
        else if (key == "mlfq_levels" && value >= 3 && value <= 6) s.mlfqLevels = (int)value;
        else if (key == "mlfq_base_quantum" && value >= 1 && value <= 1000) s.mlfqBaseQuantum = (int)value;
        else if (key == "boost_period" && value >= 0 && value <= 1000000) s.boostPeriod = (int)value;
        else if (key == "gantt_blocks" && value >= 1 && value <= 1000) s.ganttBlocks = (int)value;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Reports
// ---------------------------------------------------------------------------
bool FileManager::saveRunReport(const std::string& path, const SimResult& r,
                                const ProcessTable& table, const GanttChart& gantt) {
    std::ofstream file(path.c_str());
    if (!file.is_open()) return false;
    file << "Algorithm: " << r.name << "\n"
         << "Processes: " << r.processCount << "\n"
         << "Average waiting time    : " << toFixed(r.avgWaiting, 2) << "\n"
         << "Average turnaround time : " << toFixed(r.avgTurnaround, 2) << "\n"
         << "Average response time   : " << toFixed(r.avgResponse, 2) << "\n"
         << "Maximum waiting time    : " << r.maxWaiting << "\n"
         << "Context switches        : " << r.contextSwitches << "\n"
         << "CPU utilisation         : " << toFixed(r.cpuUtilization, 2) << "%\n\n";

    file << "Per-process results\n";
    file << padRight("PID", 10) << padLeft("Arrival", 12) << padLeft("Burst", 9) << padLeft("Prio", 6)
         << padLeft("Start", 12) << padLeft("Finish", 12) << padLeft("TAT", 10) << padLeft("WT", 10) << "\n";
    for (ListNode<Process>* n = table.first(); n != nullptr; n = n->next) {
        const Process& p = n->data;
        file << padRight("P" + std::to_string(p.pid), 10) << padLeft(std::to_string(p.arrival), 12)
             << padLeft(std::to_string(p.burst), 9) << padLeft(std::to_string(p.priority), 6)
             << padLeft(std::to_string(p.startTime), 12) << padLeft(std::to_string(p.finishTime), 12)
             << padLeft(std::to_string(p.turnaround()), 10) << padLeft(std::to_string(p.waiting()), 10) << "\n";
    }

    file << "\nFull Gantt chart (" << gantt.blockCount() << " blocks): start-end process\n";
    for (ListNode<GanttBlock>* b = gantt.first(); b != nullptr; b = b->next) {
        file << b->data.start << "-" << b->data.end << " "
             << (b->data.pid == IDLE_PID ? std::string("IDLE") : "P" + std::to_string(b->data.pid)) << "\n";
    }
    return file.good();
}

bool FileManager::saveComparison(const std::string& txtPath, const std::string& csvPath,
                                 const SimResult results[], int count, int processCount) {
    std::ofstream txt(txtPath.c_str());
    std::ofstream csv(csvPath.c_str());
    if (!txt.is_open() || !csv.is_open()) return false;

    txt << "Comparison of all algorithms on " << processCount << " processes\n\n";
    txt << padRight("Algorithm", 28) << padLeft("Avg WT", 10) << padLeft("Avg TAT", 10)
        << padLeft("Avg RT", 10) << padLeft("Max WT", 9) << padLeft("Switches", 10)
        << padLeft("CPU %", 8) << padLeft("Time ms", 9) << "\n";
    csv << "algorithm,avg_waiting,avg_turnaround,avg_response,max_waiting,context_switches,cpu_utilisation,run_time_ms\n";
    for (int i = 0; i < count; i++) {
        const SimResult& r = results[i];
        txt << padRight(r.name, 28) << padLeft(toFixed(r.avgWaiting, 2), 10)
            << padLeft(toFixed(r.avgTurnaround, 2), 10) << padLeft(toFixed(r.avgResponse, 2), 10)
            << padLeft(std::to_string(r.maxWaiting), 9) << padLeft(std::to_string(r.contextSwitches), 10)
            << padLeft(toFixed(r.cpuUtilization, 1), 8) << padLeft(toFixed(r.runTimeMs, 1), 9) << "\n";
        csv << r.name << "," << toFixed(r.avgWaiting, 2) << "," << toFixed(r.avgTurnaround, 2) << ","
            << toFixed(r.avgResponse, 2) << "," << r.maxWaiting << "," << r.contextSwitches << ","
            << toFixed(r.cpuUtilization, 2) << "," << toFixed(r.runTimeMs, 2) << "\n";
    }
    return txt.good() && csv.good();
}
