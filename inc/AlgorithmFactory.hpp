#pragma once

#include "SRTFAlgorithm.hpp"
#include "RoundRobinAlgorithm.hpp"
#include "FCFSAlgorithm.hpp"
#include "PreemptivePriorityAlgorithm.hpp"
#include "PreemptivePriorityAgingAlgorithm.hpp"

class AlgorithmFactory 
{
public:
    static SchedulingAlgorithm* create(SimulationParams params)
    {
        if(params.schedulingAlgorithm == "RR")       return new RoundRobinAlgorithm();
        if(params.schedulingAlgorithm == "FCFS")     return new FCFSAlgorithm();
        if(params.schedulingAlgorithm == "SRTF")     return new SRTFAlgorithm();
        if(params.schedulingAlgorithm == "PP") return new PreemptivePriorityAlgorithm();
        if(params.schedulingAlgorithm == "PP_AGING") return new PreemptivePriorityAgingAlgorithm(params);
        
        std::cout << "Unknown algorithm: " << params.schedulingAlgorithm << ", defaulting to RR" << std::endl;
        return new RoundRobinAlgorithm();
    }
};