#pragma once

#include "Process.hpp"
#include <string>
#include <list>

class ReplacementPolicy 
{
public:
    virtual Process* getVictim(unsigned long long currentTime) = 0;
    virtual void onProcessUsed(Process* p) = 0;
    virtual void onProcessEvicted(Process* p) = 0;
    virtual std::string getName() const = 0;
    virtual void onProcessInserted(Process* p) = 0;
};