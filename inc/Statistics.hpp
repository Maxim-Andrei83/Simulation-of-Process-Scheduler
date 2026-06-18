#pragma once
#include <string>
#include <unordered_map>
#include <vector>

class Statistics 
{
public:
    Statistics(unsigned int numProcessors);

    // per-process events
    void recordRelease(int pid, unsigned long long releaseTime);
    void recordFirstDispatch(int pid, unsigned long long time);
    void recordTermination(int pid, unsigned long long completionTime, unsigned int totalCpuTime);

    // memory events
    void recordResidentDispatch();   // proces deja in RAM la dispatch
    void recordSwapIn();             // proces adus de pe disc in RAM
    void recordPolicyEviction();
    void recordEagerEviction();

    // finalize
    void setEndTime(unsigned long long t);
    void report(const std::string& algorithmName, const std::string& policyName, const std::string& jsonPath = "../output/stats.json");
    void addBusyTime(unsigned int t);
    void recordContextSwitch();

    // computed metrics
    double getAvgWaiting() const;
    double getAvgTurnaround() const;
    double getAvgResponse() const;
    double getCpuUtilization() const;
    double getThroughput() const;
    double getResidencyRatio() const;

    // raw counters
    unsigned int getResidentDispatches() const;
    unsigned int getSwapIns()            const;
    unsigned int getPolicyEvictions()    const;
    unsigned int getEagerEvictions()     const;
    unsigned int getTerminatedCount()    const;
    unsigned long long getTotalBusyTime() const;
    unsigned long long getEndTime()      const;
    unsigned int getContextSwitches()    const;

#ifndef UNIT_TESTING
private:
#endif
    unsigned int numProcessors;
    unsigned long long endTime = 0;

    struct ProcInfo 
    {
        unsigned long long release = 0;
        unsigned long long firstDispatch = 0;
        bool dispatched = false;
        unsigned long long completion = 0;
        unsigned int totalCpuTime = 0;
    };
    std::unordered_map<int, ProcInfo> procs;

    unsigned long long totalBusyTime = 0;
    unsigned int residentDispatches = 0;
    unsigned int swapIns = 0;
    unsigned int terminatedCount = 0;
    unsigned int contextSwitches = 0;

    unsigned int policyEvictions = 0;
    unsigned int eagerEvictions = 0;
};