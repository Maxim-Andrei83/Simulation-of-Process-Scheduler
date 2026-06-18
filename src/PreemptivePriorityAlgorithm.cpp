#include "../inc/PreemptivePriorityAlgorithm.hpp"

void PreemptivePriorityAlgorithm::addProcess(Process* p) 
{
    readyQueue.push_back(p);
}

Process* PreemptivePriorityAlgorithm::getBestCandidate(unsigned long long currentTime) const
{
        auto it = std::min_element(readyQueue.begin(), readyQueue.end(), 
        [](Process* a, Process* b) 
        {
            if(a->get_priority() == b->get_priority()) 
            {
                unsigned int remaining_time_a = a->get_remaining_time() == 0 ? 
                               a->get_cpu_execution_intervals()[a->get_current_interval()] : 
                               a->get_remaining_time();
                unsigned int remaining_time_b = b->get_remaining_time() == 0 ?
                               b->get_cpu_execution_intervals()[b->get_current_interval()] : 
                               b->get_remaining_time();

                if(remaining_time_a == remaining_time_b) 
                {
                    if(a->get_release_time() == b->get_release_time()) 
                    {
                        return a->get_process_id() < b->get_process_id(); // tie breaker by process id
                    }
                    return a->get_release_time() < b->get_release_time(); // tie breaker by release time
                }
                return remaining_time_a < remaining_time_b;
            }
            return a->get_priority() < b->get_priority();
        });
    return *it;
}

Process* PreemptivePriorityAlgorithm::getNext(unsigned long long currentTime) 
{
    if(readyQueue.empty()) return nullptr;
    // find process with highest priority (lowest priority number), if tie, take the shortest remaining time

    Process* it = getBestCandidate(currentTime); 

    Process* p = it;
    readyQueue.erase(std::find(readyQueue.begin(), readyQueue.end(), p));
    return p;
}

std::pair<Process*, unsigned long long> PreemptivePriorityAlgorithm::getNextAgingPreemptionCandidate(unsigned long long currentTime, Process* running, int agingDelta, unsigned long long agingInterval)
{
    return {nullptr, ULLONG_MAX};
}


Processor* PreemptivePriorityAlgorithm::shouldPriorityPreempt(Process* newProcess, std::vector<Processor>& processors, unsigned long long currentTime) const
{
    // if there is a free CPU, no preemption needed
    for(auto& proc : processors) 
    {
        if(proc.check_is_idle()) return nullptr;
    }

    // this function is called only in processRelease
    unsigned int newProcessPriority = newProcess->get_priority();

    Processor* worst = nullptr;
    for(auto& proc : processors) 
    {
        if(proc.get_state() == ProcessorState::RUNNING_USER_PROCESS) 
        { // I found a running user processor
            Process* running = proc.get_currentProcess();
            if(running->get_priority() > newProcessPriority) 
            { // if it's worse than the new process, I try to find the worst of the worst
                if(worst == nullptr || running->get_priority() > worst->get_currentProcess()->get_priority()) 
                {
                    worst = &proc; 
                }
            }
        }
    }
    return worst;
}

void PreemptivePriorityAlgorithm::removeProcess(Process* p)
{
    readyQueue.erase(std::remove(readyQueue.begin(), readyQueue.end(), p), readyQueue.end());
}

bool PreemptivePriorityAlgorithm::usesQuantum() const 
{
    return false;
}

bool PreemptivePriorityAlgorithm::isEmpty() const 
{
    return readyQueue.empty();
}

std::string PreemptivePriorityAlgorithm::getName() const 
{
    return "Preemptive Priority";
}

bool PreemptivePriorityAlgorithm::supportsAging() const 
{
    return false;
}