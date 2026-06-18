#pragma once

#include "Process.hpp"
#include "ReplacementPolicy.hpp"
#include <list>
#include <queue>

class MemoryManager 
{
public:
    MemoryManager(unsigned int totalRAM, ReplacementPolicy* policy);

    bool canFit(Process* p) const;
    void load(Process* p, unsigned long long currentTime);
    void reserve(Process* p);        // reserve RAM before load
    void finalizeLoad(Process* p, unsigned long long currentTime); // complete load
    void evict(Process* p);
    Process* getVictim(unsigned long long currentTime);
    void onProcessUsed(Process* p);
    unsigned int getAvailableRAM() const;
    bool isInRAM(Process* p) const;

    // suspended queue management
    bool hasSuspended() const;
    Process* getSuspended();
    void deleteSuspendedProcess(Process* p);
    void addSuspended(Process* p);

    std::vector<Process*> getProcessesThatFit();

private:
    unsigned int totalRAM;
    unsigned int usedRAM;
    ReplacementPolicy* policy;
    std::list<Process*> inRAM;
    std::list<Process*> suspendedQueue;
};