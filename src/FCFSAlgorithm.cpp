#include "../inc/FCFSAlgorithm.hpp"

void FCFSAlgorithm::addProcess(Process* p) {
    readyQueue.push_back(p);
}

Process* FCFSAlgorithm::getBestCandidate(unsigned long long currentTime) const
{
    (void)currentTime;
    return readyQueue.front();
}

Process* FCFSAlgorithm::getNext(unsigned long long currentTime)
{
    if(readyQueue.empty()) return nullptr;
    Process* p = getBestCandidate(currentTime);
    readyQueue.pop_front();
    return p;
}

void FCFSAlgorithm::removeProcess(Process* p)
{
    readyQueue.remove(p);
}

std::pair<Process*, unsigned long long> FCFSAlgorithm::getNextAgingPreemptionCandidate(unsigned long long currentTime, Process* running, int agingDelta, unsigned long long agingInterval)
{
    return {nullptr, ULLONG_MAX};
}


bool FCFSAlgorithm::isEmpty() const {
    return readyQueue.empty();
}

std::string FCFSAlgorithm::getName() const {
    return "First-Come-First-Serve";
}

bool FCFSAlgorithm::usesQuantum() const {
    return false;
}

Processor* FCFSAlgorithm::shouldPriorityPreempt(Process* newProcess, std::vector<Processor>& processors, unsigned long long currentTime) const
{
    return nullptr;
}

bool FCFSAlgorithm::supportsAging() const 
{
    return false;
}
