#pragma once

#include "Process.hpp"
#include "Processor.hpp"
#include "SystemProcess.hpp"
#include <algorithm>

class StateManager 
{
public:
    // process state transitions
    void makeReady(Process* p, unsigned long long currentTime);
    void makeRunning(Process* p, Processor* proc, unsigned long long currentTime);
    void makeTerminated(Process* p);
    void makeSyscall(Process* p);
    void changeOnPreemption(Process* p, unsigned long long currentTime);
    void makeSuspended(Process* process);

    // processor state transitions  
    void freeProcessor(Processor* proc);
    
    // find processor
    Processor* findProcessorFor(Process* p, std::vector<Processor>& processors);
};