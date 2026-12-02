#ifndef MENU_H
#define MENU_H

#include "ProcessTable.h"
#include "GanttChart.h"
#include "Settings.h"
#include "Scheduler.h"

// ---------------------------------------------------------------------------
// Menu - the console user interface. Owns the process table, the Gantt chart
// of the last run and the settings. Every change is saved to file at once.
// ---------------------------------------------------------------------------
class Menu {
private:
    ProcessTable table;
    GanttChart gantt;
    Settings settings;

    void printMainMenu() const;
    void autoSave();

    void addProcess();
    void deleteProcess();
    void searchProcess();
    void displayProcesses();
    void generateWorkload();
    void loadFromFile();
    void saveToFile();
    void runOneAlgorithm(int which);
    void compareAll();
    void changeSettings();
    void clearAll();
    void runTests();

    bool requireProcesses() const;
    void printResultTable(int maxRows) const;
    static void printResultSummary(const SimResult& r);

public:
    Menu();
    void run();
};

#endif
