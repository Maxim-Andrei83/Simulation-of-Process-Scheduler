#include "../inc/MemoryManager.hpp"

MemoryManager::MemoryManager(unsigned int totalRAM, ReplacementPolicy* policy) : totalRAM(totalRAM), usedRAM(0), policy(policy) {}

bool MemoryManager::canFit(Process* p) const
{
    return (usedRAM + p->get_ram_memory() <= totalRAM);
}

void MemoryManager::reserve(Process* p)
{
    usedRAM += p->get_ram_memory(); // reserve space
    // NOT added to inRAM yet - it's in transit
}

void MemoryManager::finalizeLoad(Process* p, unsigned long long currentTime)
{
    inRAM.push_back(p);
    // usedRAM already incremented in reserve()
    p->set_in_ram(true);
    p->set_loaded_into_ram_time(currentTime);
    policy->onProcessInserted(p);
}

void MemoryManager::load(Process* p, unsigned long long currentTime)
{
    reserve(p);
    finalizeLoad(p, currentTime);
}

void MemoryManager::evict(Process* p)
{
    inRAM.remove(p);
    usedRAM -= p->get_ram_memory();
    p->set_in_ram(false);
    p->set_schedule_version(p->get_schedule_version() + 1); // only affects AGING_PREEMPT
    policy->onProcessEvicted(p);
}

Process* MemoryManager::getVictim(unsigned long long currentTime)
{
    return policy->getVictim(currentTime);
}

void MemoryManager::onProcessUsed(Process* p)
{
    policy->onProcessUsed(p);
}

unsigned int MemoryManager::getAvailableRAM() const
{
    return totalRAM - usedRAM;
}

bool MemoryManager::isInRAM(Process* p) const
{
    for(auto* proc : inRAM)
        if(proc->get_process_id() == p->get_process_id())
            return true;
    return false;
}

bool MemoryManager::hasSuspended() const
{
    return !suspendedQueue.empty();
}

Process* MemoryManager::getSuspended()
{
    Process* p = suspendedQueue.front();
    suspendedQueue.pop_front();
    return p;
}

void MemoryManager::deleteSuspendedProcess(Process* p)
{
    suspendedQueue.remove(p);
}

void MemoryManager::addSuspended(Process* p)
{
    suspendedQueue.push_back(p);
}

// MemoryManager handles checking which suspended processes fit
std::vector<Process*> MemoryManager::getProcessesThatFit()
{
    unsigned int usedRAMUntilNow = usedRAM;
    std::vector<Process*> result;
    auto it = suspendedQueue.begin();
    while(it != suspendedQueue.end()) 
    {
        // loading processes are still in the suspended queue
        if((*it)->get_state() == ProcessState::ON_SYSCALL || (*it)->get_state() == ProcessState::LOADING) 
        {
            ++it;
            continue;
        }

        if(usedRAMUntilNow + (*it)->get_ram_memory() <= totalRAM)
        {
            result.push_back(*it);
            usedRAMUntilNow += (*it)->get_ram_memory();
            it = suspendedQueue.erase(it);
        } 
        else
        {
            ++it;
        }
    }
    return result;
}