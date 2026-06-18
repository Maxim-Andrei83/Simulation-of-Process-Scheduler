#pragma once

#include "SchedulingAlgorithm.hpp"
#include <vector>
#include <string>
#include <algorithm>

class PreemptivePriorityAlgorithm : public SchedulingAlgorithm 
{
public:
    void addProcess(Process* p) override;
    Process* getNext(unsigned long long currentTime) override;
    bool isEmpty() const override;
    std::string getName() const override;
    bool usesQuantum() const override;
    Processor* shouldPriorityPreempt(Process* newProcess, std::vector<Processor>& processors, unsigned long long currentTime) const override;
    bool supportsAging() const override;
    Process* getBestCandidate(unsigned long long currentTime) const override;
    void removeProcess(Process* p) override;
    std::pair<Process*, unsigned long long> getNextAgingPreemptionCandidate(unsigned long long currentTime, Process* running, int agingDelta, unsigned long long agingInterval) override;


private:
    std::vector<Process*> readyQueue;
};