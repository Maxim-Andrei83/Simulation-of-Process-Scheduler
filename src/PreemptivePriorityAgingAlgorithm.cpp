#include "../inc/PreemptivePriorityAgingAlgorithm.hpp"
#include <iostream>

void PreemptivePriorityAgingAlgorithm::addProcess(Process* p) 
{
    readyQueue.push_back(p);
}

Process* PreemptivePriorityAgingAlgorithm::getBestCandidate(unsigned long long currentTime) const
{
    if(readyQueue.empty()) return nullptr;

    // same logic as getNext but without erase
    auto it = std::min_element(readyQueue.begin(), readyQueue.end(), 
        [currentTime, this](Process* a, Process* b) {
            int effective_priority_a = (int)a->get_priority() - (int)((currentTime - a->get_start_waiting_time_in_ready_queue()) / params.agingInterval);
            int effective_priority_b = (int)b->get_priority() - (int)((currentTime - b->get_start_waiting_time_in_ready_queue()) / params.agingInterval);
            if(effective_priority_a < 1) effective_priority_a = 1; // priority cannot go below 1
            if(effective_priority_b < 1) effective_priority_b = 1;

            if(effective_priority_a == effective_priority_b) 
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
            
            return effective_priority_a < effective_priority_b;
        });

    return *it;
}

Process* PreemptivePriorityAgingAlgorithm::getNext(unsigned long long currentTime) 
{
    if(readyQueue.empty()) return nullptr;

    // find process with highest priority (lowest priority number), if tie, take the shortest remaining time
    Process* it = getBestCandidate(currentTime);
    Process* p = it;
    readyQueue.erase(std::find(readyQueue.begin(), readyQueue.end(), p));
    return p;
}

Processor* PreemptivePriorityAgingAlgorithm::shouldPriorityPreempt(Process* newProcess, std::vector<Processor>& processors, unsigned long long currentTime) const
{
        // if free CPU exists, no preemption needed
    for(auto& proc : processors) 
    {
        if(proc.check_is_idle()) return nullptr;
    }

    // new process just arrived - remaining_time = 0, use base priority
    // no aging for newly arrived process
    unsigned int newPriority = newProcess->get_priority();

    Processor* worst = nullptr;
    for(auto& proc : processors) 
    {
        if(proc.get_state() == ProcessorState::RUNNING_USER_PROCESS) 
        {
            Process* running = proc.get_currentProcess();
            if(running->get_priority() > newPriority) 
            {
                if(worst == nullptr || 
                   running->get_priority() > worst->get_currentProcess()->get_priority()) 
                {
                    worst = &proc;
                }
            }
        }
    }
    return worst;
}

std::pair<Process*, unsigned long long> PreemptivePriorityAgingAlgorithm::getNextAgingPreemptionCandidate(unsigned long long currentTime, Process* running, int agingDelta, unsigned long long agingInterval)
{
    // effective_R(t) < effective_C - agingDelta
    // base_R - (t - get_start_waiting_time_in_ready_queue_R)/ageTick < base_C - agingDelta
    // t > get_start_waiting_time_in_ready_queue_R + (base_R - base_C + agingDelta) * ageTick

    if(running == nullptr)
        return {nullptr, ULLONG_MAX};

    Process* selected = nullptr;
    unsigned long long bestTime = ULLONG_MAX;

    for(Process* waiting : readyQueue)
    {
        if(waiting == nullptr)
            continue;

        long long priorityDiff = (long long)waiting->get_priority() - (long long)running->get_priority() + agingDelta;

        // if the process is not eligible because running priority is way worse than waiting priority + delta
        if(priorityDiff <= 0)
            continue;

        unsigned long long agingTime = waiting->get_start_waiting_time_in_ready_queue() + (unsigned long long)priorityDiff * agingInterval;

        if(agingTime <= currentTime)
            continue;

        if(agingTime < bestTime)
        {
            bestTime = agingTime;
            selected = waiting;
        }
    }

    return {selected, bestTime};
}



void PreemptivePriorityAgingAlgorithm::removeProcess(Process* p)
{
    readyQueue.erase(std::remove(readyQueue.begin(), readyQueue.end(), p), readyQueue.end());
}

bool PreemptivePriorityAgingAlgorithm::isEmpty() const {
    return readyQueue.empty();
}

std::string PreemptivePriorityAgingAlgorithm::getName() const {
    return "Preemptive Priority with Aging";
}

bool PreemptivePriorityAgingAlgorithm::usesQuantum() const {
    return false;
}

bool PreemptivePriorityAgingAlgorithm::supportsAging() const {
    return true;
}
