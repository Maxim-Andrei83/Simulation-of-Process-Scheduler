#pragma once
#include "Process.hpp"
#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <cerrno>
 
// A snapshot of one process at one moment (recorded after each event).
struct Snapshot 
{
    unsigned long long time;
    unsigned int processId;
    std::string state;
    bool inRAM;
    int processorId;
};

struct ProcessorSnapshot {
    unsigned long long time;
    int processorId;
    std::string state;     // "IDLE", "USER", "SYS"
    int processId;         // running process, or -1
};
 
inline std::string stateToString(ProcessState s) 
{
    switch(s) 
    {
        case ProcessState::READY:      return "READY";
        case ProcessState::RUNNING:    return "RUNNING";
        case ProcessState::SUSPENDED:  return "SUSPENDED";
        case ProcessState::TERMINATED: return "TERMINATED";
        case ProcessState::ON_SYSCALL: return "SYSCALL";
        case ProcessState::LOADING:    return "LOADING";
        default:                       return "UNKNOWN";
    }
}
 
class Logger 
{
public:
    void logEvent(unsigned long long time, std::string message);
    void logSnapshot(Snapshot s);
    void setSimEndTime(unsigned long long t) { simEndTime = t; }
    void exportText(std::string filename);
    void exportJSON(std::string filename);
    void logProcessorSnapshot(ProcessorSnapshot s);
 
    std::vector<std::string> eventLog;
    std::vector<Snapshot> snapshots;
    unsigned long long simEndTime = 0;
    std::vector<ProcessorSnapshot> processorSnapshots;
};