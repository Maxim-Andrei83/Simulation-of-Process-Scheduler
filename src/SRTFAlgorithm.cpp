#include "../inc/SRTFAlgorithm.hpp"
#include <algorithm>

void SRTFAlgorithm::addProcess(Process* p) 
{
    readyQueue.push_back(p);
}

Process* SRTFAlgorithm::getBestCandidate(unsigned long long currentTime) const
{
    auto it = std::min_element(readyQueue.begin(), readyQueue.end(), 
        [](Process* a, Process* b) {
            unsigned int remA = a->get_remaining_time() == 0 ? 
                               a->get_cpu_execution_intervals()[a->get_current_interval()] : 
                               a->get_remaining_time();
            unsigned int remB = b->get_remaining_time() == 0 ? 
                               b->get_cpu_execution_intervals()[b->get_current_interval()] : 
                               b->get_remaining_time();
            if(remA == remB) {
                if(a->get_release_time() == b->get_release_time()) {
                    return a->get_process_id() < b->get_process_id(); // tie breaker by process id
                }
                return a->get_release_time() < b->get_release_time(); // tie breaker by release time
            }
            return remA < remB;
        });
    return *it;
}

Process* SRTFAlgorithm::getNext(unsigned long long currentTime) 
{
    (void)currentTime;
    
    if(readyQueue.empty()) return nullptr;
    // find process with shortest remaining time, if the process has remaining time = 0 (process not started) then take the cpu burst

    Process* it = getBestCandidate(currentTime);
    Process* p = it;
    readyQueue.erase(std::find(readyQueue.begin(), readyQueue.end(), p));
    return p;
}

bool SRTFAlgorithm::isEmpty() const 
{
    return readyQueue.empty();
}

std::string SRTFAlgorithm::getName() const 
{
    return "Shortest Remaining Time First";
}

bool SRTFAlgorithm::usesQuantum() const 
{
    return false;
}

bool SRTFAlgorithm::supportsAging() const 
{
    return false;
}

void SRTFAlgorithm::removeProcess(Process* p) 
{
    readyQueue.erase(std::remove(readyQueue.begin(), readyQueue.end(), p), readyQueue.end());
}

std::pair<Process*, unsigned long long> SRTFAlgorithm::getNextAgingPreemptionCandidate(unsigned long long currentTime, Process* running, int agingDelta, unsigned long long agingInterval)
{
    return {nullptr, ULLONG_MAX};
}


Processor* SRTFAlgorithm::shouldPriorityPreempt(Process* newProcess, std::vector<Processor>& processors, unsigned long long currentTime) const
{
    // if there is a free CPU, no preemption needed
    for(auto& proc : processors) 
    {
        if(proc.check_is_idle()) 
        {
            return nullptr;
        }
    }

    // this function is called only in processRelease
    unsigned int newProcessExecutionTime = newProcess->get_cpu_execution_intervals()[newProcess->get_current_interval()];

    Processor* worst = nullptr;
    for(auto& proc : processors) 
    {
        if(proc.get_state() == ProcessorState::RUNNING_USER_PROCESS) 
        { // I found a running user processor
            Process* running = proc.get_currentProcess();
            if((running->get_remaining_time() - (currentTime - running->get_start_time())) > newProcessExecutionTime) 
            { // if it's worse than the new process, I try to find the worst of the worst
                if(worst == nullptr || (running->get_remaining_time() + running->get_start_time() > worst->get_currentProcess()->get_remaining_time() + worst->get_currentProcess()->get_start_time())) 
                {
                    worst = &proc; // cpuburstRunningRemainingTime - (currentTime - running->get_start_time()) > cpuburstWorstRemainingTime - (currentTime - worst->get_currentProcess()->get_start_time())
                }
            }
        }
    }
    return worst;
}