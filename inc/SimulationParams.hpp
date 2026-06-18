#pragma once

#include <string>

struct SimulationParams 
{
    int noCPUs;
    int ramSize;
    int timeSlice;
    int systemRelease;
    int diskTransferRate;
    std::string schedulingAlgorithm;
    std::string replacementPolicy;

    bool eagerEviction = true; 

    unsigned int agingInterval = 5; // every agingInterval time units, increase the priority of waiting processes
    unsigned int agingDelta = 1; // if effective priority of waiting process is better than running process by agingDelta, preempt
    unsigned int minRunTime = 3; // minimum time a process should run before it can be preempted for aging, to avoid too frequent preemptions/ ping-pong problem
    unsigned int minResidencyTime = 10; // minimum time a process should have been in RAM before it can be evicted to avoid evicting processes that just got loaded and haven't had chance to run yet
};