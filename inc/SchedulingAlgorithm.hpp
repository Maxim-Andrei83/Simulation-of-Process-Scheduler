#pragma once

#include "Process.hpp"
#include "Processor.hpp"
#include <string>
#include <climits>
#include <utility>

class SchedulingAlgorithm {
public:
    virtual void addProcess(Process* p) = 0;
    virtual Process* getNext(unsigned long long currentTime) = 0;
    virtual bool isEmpty() const = 0;
    virtual std::string getName() const = 0;
    virtual bool usesQuantum() const = 0;
    // nullptr means no running process or no preemption needed
    virtual Processor* shouldPriorityPreempt(Process* newProcess, std::vector<Processor>& processors, unsigned long long currentTime) const = 0;
    virtual bool supportsAging() const = 0;
    // non-destructive - returns best candidate without removing
    virtual Process* getBestCandidate(unsigned long long currentTime) const = 0;
    virtual void removeProcess(Process* p) = 0;
    virtual std::pair<Process*, unsigned long long> getNextAgingPreemptionCandidate(unsigned long long currentTime, Process* running, int agingDelta, unsigned long long agingInterval) = 0;

};