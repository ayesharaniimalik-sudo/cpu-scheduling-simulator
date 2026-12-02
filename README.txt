CS 216L Data Structures Lab - Semester Project
P19 - CPU Scheduling Simulator            Group G05, BSCS-F-25-B
Instructor: Mr. Shakir Hussain

GROUP MEMBERS
  Ayesha Rani      2501338   (Group Leader)
  Muhammad Saaib   2501305
  Sameer Tahir     2501272

------------------------------------------------------------------
COMPILE (run these from this folder, the one that contains src/)
------------------------------------------------------------------
  Windows: double-click build.bat
     or:   g++ -std=c++17 -Wall -Iinclude src/*.cpp -o scheduler.exe

  Linux:   g++ -std=c++17 -Wall -Iinclude src/*.cpp -o scheduler

  Dataset generator (optional, the 1000-record dataset is already in data/):
           g++ -std=c++17 -Iinclude data/generator.cpp -o data/generator
           data/generator 1000 42 data/processes_1000.csv
           (arguments: number of processes, seed, output file)

------------------------------------------------------------------
RUN
------------------------------------------------------------------
  Start the program FROM THIS FOLDER so it can find data/:
     scheduler.exe        (Windows)
     ./scheduler          (Linux)

  At start the program loads data/processes.csv (1000 processes) and
  data/settings.txt. Every change is saved straight away.

  Suggested demo order:
     3  search a PID (hash table lookup)
     6  load data/example_4.csv, then 8-12 to run each algorithm
     6  load data/processes_1000.csv, then 13 to compare all algorithms
     16 run the 16 built-in test cases

  To use a new dataset: option 6 and type its path. Accepted format:
     pid,arrival,burst,priority      (header optional, any column order)
  Separators , ; tab or space; PIDs like 12 or P12; missing priority = 0.
  Bad or duplicate lines are skipped and reported.

------------------------------------------------------------------
FOLDERS
------------------------------------------------------------------
  src/              all .cpp files
  include/          all .h files (one class per data structure)
  data/             processes_1000.csv (test dataset), generator.cpp,
                    example_4.csv, processes.csv, settings.txt
  docs/Report.pdf   project report
  docs/screenshots/ every menu option working

DATA STRUCTURES (all written from scratch, no STL)
  LinkedList<T>      process table (sorted by arrival) and Gantt chart
  HashTable<K,V>     PID -> process lookup (chaining + rehashing)
  Queue<T>           FCFS and MLFQ levels
  CircularQueue<T>   Round Robin
  MinHeap<T>         SJF and Priority with aging

LINKS
  GitHub: https://github.com/ayesharaniimalik-sudo/cpu-scheduling-simulator
  Video: https://www.youtube.com/watch?v=mAFoROnOfHs
