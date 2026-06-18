#include "../inc/RoundRobinAlgorithm.hpp"

void RoundRobinAlgorithm::addProcess(Process* p) {
    readyQueue.push_back(p);
}

Process* RoundRobinAlgorithm::getBestCandidate(unsigned long long currentTime) const
{
    (void)currentTime;
    return readyQueue.front();
}

Process* RoundRobinAlgorithm::getNext(unsigned long long currentTime) 
{
    (void)currentTime;
    
    if(readyQueue.empty()) return nullptr;
    Process* p = getBestCandidate(currentTime);
    readyQueue.pop_front();
    return p;
}

void RoundRobinAlgorithm::removeProcess(Process* p)
{
    readyQueue.remove(p);
}

std::pair<Process*, unsigned long long> RoundRobinAlgorithm::getNextAgingPreemptionCandidate(unsigned long long currentTime, Process* running, int agingDelta, unsigned long long agingInterval)
{
    return {nullptr, ULLONG_MAX};
}


bool RoundRobinAlgorithm::isEmpty() const {
    return readyQueue.empty();
}

bool RoundRobinAlgorithm::usesQuantum() const {
    return true;
}

bool RoundRobinAlgorithm::supportsAging() const {
    return false;
}

std::string RoundRobinAlgorithm::getName() const {
    return "Round Robin";
}

Processor* RoundRobinAlgorithm::shouldPriorityPreempt(Process* newProcess, std::vector<Processor>& processors, unsigned long long currentTime) const
{
    return nullptr;
}