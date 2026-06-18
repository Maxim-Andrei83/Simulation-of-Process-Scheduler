#include "../inc/LRUPolicy.hpp"

Process* LRUPolicy::getVictim(unsigned long long currentTime)
{   
    for(auto* p : usageOrder) 
    {
        if((p->get_state() == ProcessState::READY  || p->get_state() == ProcessState::ON_SYSCALL) && currentTime - p->get_loaded_into_ram_time() >= minResidencyTime) 
        {
            return p;
        }
    }
    
    return nullptr; // only RUNNING/LOADING processes in RAM, can't evict
}

void LRUPolicy::onProcessUsed(Process* p)
{
    // remove from current position
    usageOrder.remove(p);
    // add to back (most recently used)
    usageOrder.push_back(p);
}

void LRUPolicy::onProcessInserted(Process* p)
{
    // new in RAM - most-recently-used end
    usageOrder.remove(p);
    usageOrder.push_back(p);
}

void LRUPolicy::onProcessEvicted(Process* p)
{
    usageOrder.remove(p);
}

std::string LRUPolicy::getName() const
{
    return "LRU";
}