#pragma once

#include "SystemProcess.hpp"
#include "SimulationParams.hpp"
#include "SchedulingAlgorithm.hpp"
#include "Logger.hpp"
#include "Processor.hpp"
#include "StateManager.hpp"
#include "Event.hpp"
#include "MemoryManager.hpp"
#include "Statistics.hpp"
#include <functional>
#include <vector>
#include <climits>
#include <algorithm>

class Scheduler 
{
public:
    Scheduler(SchedulingAlgorithm* algorithm, SimulationParams params, Logger* logger, MemoryManager& memoryManager, Statistics& stats): algorithm(algorithm), params(params), logger(logger), memoryManager(memoryManager), stats(stats) {}

    // callback to push events to simulation's event queue
    void setEventCallback(std::function<void(Event)> callback);
    
    // callback to get system process from simulation
    void setSystemProcessCallback(std::function<SystemProcess&()> callback);

    void setProcessorsCallback(std::function<std::vector<Processor>&()> callback);

    void setCurrentTimeCallback(std::function<unsigned long long()> callback);

    void setProcessesCallback(std::function<std::vector<Process>&()> callback);

    // unsigned long long calculateAgingPreemptTime(Process* waiting, Process* running); // for aging algorithm

    void scheduleAgingPreemption(); // check if aging preemption is needed and schedule it

    bool getHasPendingAgingRetry();
    void setHasPendingAgingRetry(bool value);
    unsigned long long getPendingAgingRetryTime();
    void setPendingAgingRetryTime(unsigned long long value);

    bool schedule();

private:
    SchedulingAlgorithm* algorithm;
    SimulationParams params;
    Logger* logger;
    MemoryManager& memoryManager;
    Statistics& stats;
    StateManager stateManager;

    std::function<void(Event)> pushEvent;
    std::function<SystemProcess&()> getSystemProcess;
    std::function<std::vector<Processor>&()> getProcessors;
    std::function<unsigned long long()> getCurrentTime;
    std::function<std::vector<Process>&()> getProcesses;

    bool hasPendingAgingRetry = false;
    unsigned long long pendingAgingRetryTime = UINT_MAX;
};