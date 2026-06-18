#pragma once
#include "Event.hpp"
#include "Process.hpp"
#include "Processor.hpp"
#include "Logger.hpp"
#include "SystemProcess.hpp"
#include "SimulationParams.hpp"
#include "SchedulingAlgorithm.hpp"
#include "Scheduler.hpp"
#include "StateManager.hpp"
#include "MemoryManager.hpp"
#include "DiskController.hpp"
#include "Statistics.hpp"
#include <queue>
#include <vector>
#include <climits>


class Simulation 
{
public:
    Simulation(SimulationParams params,
               std::vector<Process> processes, SchedulingAlgorithm* algorithm, Logger* logger, ReplacementPolicy* policy, Statistics& stats);
    
    void run();                    // main event loop

    SimulationParams getParams() const { return params; }

#ifndef UNIT_TESTING
private:
#endif
    void snapshotAll();
    void snapshotProcessors();

    void initEvents();             // create initial PROCESS_RELEASE events
    void handleEvent(Event& e);    // dispatch to correct handler
    
    bool allProcessesDone(); // check if all processes are terminated, used for system process release logic
    void loadSuspendedProcesses(); // check suspended queue and load processes that fit into RAM

    void onProcessRelease(Event& e);
    void onQuantumExpire(Event& e);
    void onIntervalDone(Event& e);
    void onSyscallDone(Event& e);
    void onDiskLoadDone(Event& e);
    void onSysProcessRelease(Event& e);
    void onAgingPreempt(Event& e);    

    SchedulingAlgorithm* algorithm;

    // parameters
    SimulationParams params;

    // components
    std::vector<Processor> processors;
    MemoryManager memoryManager;
    DiskController diskController;
    
    // queues
    std::priority_queue<Event, std::vector<Event>, std::greater<Event>> eventQueue;
    
    // data
    std::vector<Process> processes;
    
    // system process
    SystemProcess systemProcess;
    
    // statistics
    Statistics& stats;
    
    // current time
    unsigned long long currentTime;

    Scheduler scheduler;
    StateManager stateManager;

    Logger* logger;
};