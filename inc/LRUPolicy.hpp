#pragma once

#include "ReplacementPolicy.hpp"
#include <list>
#include <algorithm>

class LRUPolicy : public ReplacementPolicy 
{
public:
    LRUPolicy(unsigned int minResidencyTime) : minResidencyTime(minResidencyTime) {}
    Process* getVictim(unsigned long long currentTime) override;
    void onProcessUsed(Process* p) override;
    void onProcessEvicted(Process* p) override;
    std::string getName() const override;
    void onProcessInserted(Process* p) override;

private:
    std::list<Process*> usageOrder; // front=LRU, back=MRU
    unsigned int minResidencyTime;
};