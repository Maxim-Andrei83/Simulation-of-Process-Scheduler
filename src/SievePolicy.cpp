#include "../inc/SievePolicy.hpp"

void SievePolicy::onProcessInserted(Process* p) 
{
    fifo.push_front(p);     // new objects inserted at head
    p->set_visited(false);
}

void SievePolicy::onProcessUsed(Process* p) 
{
    p->set_visited(true);   // hit: set bit only, do NOT move (lazy promotion)
}

void SievePolicy::onProcessEvicted(Process* p) 
{
    if(handValid && *hand == p) 
    {
        // if evicting the hand, move it back to previous (next oldest) position
        if(fifo.size() == 1) 
        {
            handValid = false;  // nowhere to move, list about to be empty
        } 
        else 
        {
            hand = (hand == fifo.begin()) ? std::prev(fifo.end()) : std::prev(hand);
        }
    }
    fifo.remove(p);
}

Process* SievePolicy::getVictim(unsigned long long currentTime) 
{
    
    if(fifo.empty()) return nullptr;

    // a process is a valid victim only if not RUNNING and past min residency
    auto evictable = [&](Process* p) 
    {
        return (p->get_state() == ProcessState::READY || p->get_state() == ProcessState::ON_SYSCALL) &&
           (currentTime - p->get_loaded_into_ram_time()) >= minResidencyTime;

    };

    // if nothing is evictable, bail (prevents infinite sweep)
    bool anyEvictable = false;
    for(auto* p : fifo) if(evictable(p)) { anyEvictable = true; break; }
    if(!anyEvictable) return nullptr;

    auto o = handValid ? hand : std::prev(fifo.end());  // start at hand, else tail

    while(true) 
    {
        Process* candidate = *o;

        if(!evictable(candidate)) 
        {
            // skip (RUNNING / in residency), don't touch visited, move toward head
            o = (o == fifo.begin()) ? std::prev(fifo.end()) : std::prev(o);
        }
        else if(candidate->get_visited()) 
        {
            // survived: reset bit, keep in place, move toward head
            candidate->set_visited(false);
            o = (o == fifo.begin()) ? std::prev(fifo.end()) : std::prev(o);
        }
        else 
        {
            // visited == 0 and evictable - victim
            // hand remembers the next position (prev in queue) for next eviction
            hand = (o == fifo.begin()) ? std::prev(fifo.end()) : std::prev(o);
            handValid = true;

            return candidate;
        }
    }
}

std::string SievePolicy::getName() const 
{
    return "SIEVE";
}
