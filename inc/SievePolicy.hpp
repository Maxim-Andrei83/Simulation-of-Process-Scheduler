#include "ReplacementPolicy.hpp"

class SievePolicy : public ReplacementPolicy 
{
public:
    SievePolicy(unsigned int minResidency) : minResidencyTime(minResidency) {}
    Process* getVictim(unsigned long long currentTime) override;
    void onProcessInserted(Process* p) override;
    void onProcessUsed(Process* p) override;
    void onProcessEvicted(Process* p) override;
    std::string getName() const override;
#ifndef UNIT_TESTING
private:
#endif
    std::list<Process*> fifo; // front = head (newest), back = tail (oldest)
    std::list<Process*>::iterator hand;
    bool handValid = false;
    unsigned int minResidencyTime;
};