#pragma once

#include "LRUPolicy.hpp"
#include "SievePolicy.hpp"

class ReplacementPolicyFactory 
{
public:
    static ReplacementPolicy* createPolicy(SimulationParams params)
    {
        if(params.replacementPolicy == "SIEVE")
        {
            return new SievePolicy(params.minResidencyTime);
        }
        else if(params.replacementPolicy == "LRU")
        {
            return new LRUPolicy(params.minResidencyTime);
        }

        std::cout << "Unknown replacement policy: " << params.replacementPolicy << ", defaulting to LRU" << std::endl;
        return new LRUPolicy(params.minResidencyTime);
    }
};
