#include "../inc/Statistics.hpp"
#include <iostream>
#include <fstream>
#include <numeric>

Statistics::Statistics(unsigned int numProcessors) : numProcessors(numProcessors) {}

void Statistics::setEndTime(unsigned long long t) { endTime = t; }

void Statistics::recordRelease(int pid, unsigned long long t) 
{
    procs[pid].release = t;
}

void Statistics::recordFirstDispatch(int pid, unsigned long long t) 
{
    auto& p = procs[pid];
    if(!p.dispatched) 
    {
        p.firstDispatch = t;
        p.dispatched = true;
    }
}

void Statistics::recordTermination(int pid, unsigned long long completion, unsigned int totalCpuTime) 
{
    auto& p = procs[pid];
    p.completion = completion;
    p.totalCpuTime = totalCpuTime;
    terminatedCount++;
}

void Statistics::recordResidentDispatch() { residentDispatches++; }
void Statistics::recordSwapIn()           { swapIns++; }
void Statistics::addBusyTime(unsigned int t) { totalBusyTime += t; }
void Statistics::recordPolicyEviction() { policyEvictions++; }
void Statistics::recordEagerEviction()  { eagerEvictions++; }
void Statistics::recordContextSwitch() { contextSwitches++; }

unsigned int Statistics::getResidentDispatches() const { return residentDispatches; }
unsigned int Statistics::getSwapIns()            const { return swapIns; }
unsigned int Statistics::getPolicyEvictions()    const { return policyEvictions; }
unsigned int Statistics::getEagerEvictions()     const { return eagerEvictions; }
unsigned int Statistics::getTerminatedCount()    const { return terminatedCount; }
unsigned long long Statistics::getTotalBusyTime() const { return totalBusyTime; }
unsigned long long Statistics::getEndTime()      const { return endTime; }
unsigned int Statistics::getContextSwitches()    const { return contextSwitches; }

double Statistics::getAvgWaiting() const 
{
    double sum = 0; int numOfEntries = 0;
    for(const auto& entry : procs) 
    {
        const ProcInfo& p = entry.second;
        if(p.completion == 0) continue;
        unsigned long long turnaround = p.completion - p.release;
        sum += (double)turnaround - p.totalCpuTime;
        numOfEntries++;
    }
    return numOfEntries ? sum / numOfEntries : 0.0;
}

double Statistics::getAvgTurnaround() const 
{
    double sum = 0; int numOfEntries = 0;
    for(const auto& entry : procs) 
    {
        const ProcInfo& p = entry.second;
        if(p.completion == 0) continue;
        sum += (double)(p.completion - p.release);
        numOfEntries++;
    }
    return numOfEntries ? sum / numOfEntries : 0.0;
}

double Statistics::getAvgResponse() const 
{
    double sum = 0; int numOfEntries = 0;
    for(const auto& entry : procs) 
    {
        const ProcInfo& p = entry.second;
        if(p.completion == 0) continue;
        sum += (double)(p.firstDispatch - p.release);
        numOfEntries++;
    }
    return numOfEntries ? sum / numOfEntries : 0.0;
}

double Statistics::getCpuUtilization() const 
{
    return endTime > 0
        ? (double)totalBusyTime / ((double)numProcessors * endTime) * 100.0 : 0.0;
}

double Statistics::getThroughput() const 
{
    return endTime > 0 ? (double)terminatedCount / endTime : 0.0;
}

double Statistics::getResidencyRatio() const 
{
    return (residentDispatches + swapIns) > 0
        ? (double)residentDispatches / (residentDispatches + swapIns) * 100.0 : 0.0;
}

void Statistics::report(const std::string& algorithmName, const std::string& policyName, const std::string& jsonPath) 
{
    std::ofstream json(jsonPath);
    json << "{\n"
         << "  \"algorithm\": \"" << algorithmName << "\",\n"
         << "  \"policy\": \"" << policyName << "\",\n"
         << "  \"completed\": " << getTerminatedCount() << ",\n"
         << "  \"totalTime\": " << getEndTime() << ",\n"
         << "  \"avgWaiting\": " << getAvgWaiting() << ",\n"
         << "  \"avgTurnaround\": " << getAvgTurnaround() << ",\n"
         << "  \"avgResponse\": " << getAvgResponse() << ",\n"
         << "  \"cpuUtilization\": " << getCpuUtilization() << ",\n"
         << "  \"throughput\": " << getThroughput() << ",\n"
         << "  \"policyEvictions\": " << getPolicyEvictions() << ",\n"
         << "  \"eagerEvictions\": " << getEagerEvictions() << ",\n"
         << "  \"contextSwitches\": " << getContextSwitches() << ",\n"
         << "  \"swapIns\": " << getSwapIns() << ",\n"
         << "  \"residencyRatio\": " << getResidencyRatio() << "\n"
         << "}\n";
}