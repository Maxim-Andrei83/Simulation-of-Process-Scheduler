#include "../inc/Simulation.hpp"
#include "../inc/Event.hpp"

#include <algorithm>

Simulation::Simulation(SimulationParams params,
               std::vector<Process> processes, SchedulingAlgorithm* algorithm, Logger* logger, ReplacementPolicy* policy, Statistics& stats) : params(params), processes(processes), algorithm(algorithm), currentTime(0), logger(logger), systemProcess(params.systemRelease), memoryManager(params.ramSize, policy), stats(stats), scheduler(Scheduler(algorithm, params, logger, this->memoryManager, stats)), diskController(params.diskTransferRate)
{     
    logger->logEvent(currentTime, "Simulation created with " + std::to_string(params.noCPUs) + " CPUs, " + std::to_string(params.ramSize) + " RAM, scheduling algorithm: " + params.schedulingAlgorithm + ", replacement policy: " + policy->getName());
    for(int i = 0; i < params.noCPUs; i++) 
    {
        processors.push_back(Processor(i)); 
        processors[i].set_state(ProcessorState::IDLE);
    }

    scheduler.setEventCallback([this](Event e) { eventQueue.push(e); });
    scheduler.setSystemProcessCallback([this]() -> SystemProcess& { return this->systemProcess; });
    scheduler.setProcessorsCallback([this]() -> std::vector<Processor>& { return this->processors; });
    scheduler.setCurrentTimeCallback([this]() -> unsigned long long { return this->currentTime; });
    scheduler.setProcessesCallback([this]() -> std::vector<Process>& { return this->processes; });
}

void Simulation::snapshotAll()
{
    for (auto& p : processes) 
    {
        int cpu = (p.get_state() == ProcessState::RUNNING) ? p.get_last_processor_id() : -1;
        logger->logSnapshot({ currentTime,
                              p.get_process_id(),
                              stateToString(p.get_state()),
                              p.is_in_ram(),
                              cpu });
    }
}

void Simulation::snapshotProcessors()
{
    for (auto& proc : processors)
    {
        std::string state;
        int pid = -1;
        switch (proc.get_state())
        {
            case ProcessorState::RUNNING_USER_PROCESS:
                state = "USER";
                if (proc.get_currentProcess() != nullptr)
                    pid = proc.get_currentProcess()->get_process_id();
                break;
            case ProcessorState::RUNNING_SYS_PROCESS:
                state = "SYS";
                break;
            default:
                state = "IDLE";
        }
        logger->logProcessorSnapshot({ currentTime, proc.get_processor_id(), state, pid });
    }
}

void Simulation::run()
{
    initEvents();
    
    while(!eventQueue.empty()) 
    {
        Event e = eventQueue.top();
        eventQueue.pop();

        // check if event was cancelled
        if(e.get_is_system_process() == false && e.get_version() != UINT_MAX && e.get_version() != e.get_process()->get_schedule_version()) 
            continue;

        currentTime = e.get_time();
        logger->logEvent(currentTime, "Handling event");

        handleEvent(e);

        // capture only when we have the final states for the currentTime value
        if (eventQueue.empty() || eventQueue.top().get_time() != currentTime) 
        {
            snapshotAll();
            snapshotProcessors();
        }

        if (std::all_of(processes.begin(), processes.end(), [](const Process& p){ return p.get_state() == ProcessState::TERMINATED; }))
        {
            snapshotAll(); // final capture for terminated states
            snapshotProcessors();
            break;
        }

    }

    stats.setEndTime(currentTime);
    logger->setSimEndTime(currentTime);
}

void Simulation::initEvents()
{
    logger->logEvent(0, "InitEvents");
    
    // create a PROCESS_RELEASE event for each process
    for(auto& p : processes) 
    {
        Event event(EventType::PROCESS_RELEASE, p.get_release_time(), &p, false, p.get_schedule_version());
        eventQueue.push(event);
    }
    
    // create first system process release
    Event sysEvent(EventType::SYSPROCESS_RELEASE, params.systemRelease, nullptr, true);
    eventQueue.push(sysEvent);
}

void Simulation::handleEvent(Event& e)
{
    switch(e.get_type()) // GCOVR_EXCL_LINE
    {
        case EventType::PROCESS_RELEASE:
            onProcessRelease(e);
            break;
        case EventType::QUANTUM_EXPIRE:
            onQuantumExpire(e);
            break;
        case EventType::INTERVAL_DONE:
            onIntervalDone(e);
            break;
        case EventType::SYSCALL_DONE:
            onSyscallDone(e);
            break;
        case EventType::LOAD_FROM_DISK_DONE:
            onDiskLoadDone(e);
            break;
        case EventType::SYSPROCESS_RELEASE:
            onSysProcessRelease(e);
            break;
        case EventType::AGING_PREEMPT:
            onAgingPreempt(e);
            break;
    }
}

void Simulation::loadSuspendedProcesses()
{
    logger->logEvent(currentTime, "Checking suspended queue for processes that fit into RAM");
    auto toLoad = memoryManager.getProcessesThatFit();
    logger->logEvent(currentTime, "Processes that fit into RAM: " + std::to_string(toLoad.size()));
    for(auto* p : toLoad) 
    {
        logger->logEvent(currentTime, "Loading process " + std::to_string(p->get_process_id()) + " into RAM");\

        memoryManager.reserve(p);
        p->set_state(ProcessState::LOADING);

        // for statistics
        stats.recordSwapIn(); // for thrashing

        diskController.requestTransfer(p, currentTime, [this](Event e) {
            eventQueue.push(e);
        });
    }
    
}

void Simulation::onProcessRelease(Event& e)
{
    logger->logEvent(currentTime, "Process Release: Process " + std::to_string(e.get_process()->get_process_id()));
    Process* newProcess = e.get_process();

    if(newProcess->get_ram_memory() > params.ramSize)
    {
        logger->logEvent(currentTime, "Process " + std::to_string(newProcess->get_process_id()) + " " + " cannot fit into system's RAM memory size");
        stateManager.makeTerminated(newProcess);
        stats.recordTermination(newProcess->get_process_id(), currentTime, newProcess->get_total_cpu_time());
        return;
    }

    stats.recordRelease(newProcess->get_process_id(), newProcess->get_release_time());

    stateManager.makeReady(newProcess, currentTime);

    while(!memoryManager.canFit(newProcess))
    {
        Process* victim = memoryManager.getVictim(currentTime);
        if(victim == nullptr) break;

        logger->logEvent(currentTime, "Evicting Process " + std::to_string(victim->get_process_id()) + " to make room for Process " + std::to_string(newProcess->get_process_id()));

        // remove victim from ready queue
        algorithm->removeProcess(victim);
        memoryManager.evict(victim);
        
        if(victim->get_state() != ProcessState::ON_SYSCALL)
        {
            stateManager.makeSuspended(victim);
            memoryManager.addSuspended(victim);
        } // the syscall process is suspended when the syscall attribute is done


        stats.recordPolicyEviction();   // <-- policy chose this victim
    }

    if(memoryManager.canFit(newProcess)) 
    {
        memoryManager.load(newProcess, currentTime);
        
        Processor* toPreempt = algorithm->shouldPriorityPreempt(newProcess, processors, currentTime);

        if(toPreempt != nullptr) 
        {
            // preempt the process from toPreempt
            Process* preempted = toPreempt->get_currentProcess();

            logger->logEvent(currentTime, "Preempting Process " + std::to_string(preempted->get_process_id()) + " with version = " + std::to_string(preempted->get_schedule_version()) + " for Process " + std::to_string(newProcess->get_process_id()));

            // for statistics
            unsigned int ran = currentTime - preempted->get_start_time();
            preempted->add_cpu_time(ran);
            stats.addBusyTime(ran);

            stateManager.changeOnPreemption(preempted, currentTime);
            stateManager.freeProcessor(toPreempt);

            algorithm->addProcess(preempted);
        } 

        algorithm->addProcess(newProcess);
        scheduler.schedule();
    }
    else // I cannot evict processes currently running
    {
        logger->logEvent(currentTime, "Process " + std::to_string(newProcess->get_process_id()) + " cannot be loaded into memory and is suspended");
        // can't fit even after evictions - suspend
        stateManager.makeSuspended(newProcess);
        memoryManager.addSuspended(newProcess);
    }
}

void Simulation::onQuantumExpire(Event& e)
{
    logger->logEvent(currentTime, "Quantum Expire: Process " + std::to_string(e.get_process()->get_process_id()));
    Process* currentProcess = e.get_process();
    Processor* processorRunningCurrentProcess = stateManager.findProcessorFor(currentProcess, processors);

    stateManager.freeProcessor(processorRunningCurrentProcess);

    unsigned int ran = currentTime - currentProcess->get_start_time();
    currentProcess->add_cpu_time(ran);
    stats.addBusyTime(ran);

    currentProcess->set_remaining_time(currentProcess->get_remaining_time() - params.timeSlice);
    stateManager.makeReady(currentProcess, currentTime);

    algorithm->addProcess(currentProcess);

    scheduler.schedule();
}

void Simulation::onIntervalDone(Event& e)
{
    logger->logEvent(currentTime, "Interval Done: Process " + std::to_string(e.get_process()->get_process_id()) + " With event version = " + std::to_string(e.get_version()) + " and process version = " + std::to_string(e.get_process()->get_schedule_version()) + " and is system process = " + std::to_string(e.get_is_system_process()));
    Process* currentFinishedProcess = e.get_process();
    currentFinishedProcess->set_remaining_time(0);

    unsigned int ran = currentTime - currentFinishedProcess->get_start_time();
    currentFinishedProcess->add_cpu_time(ran);
    stats.addBusyTime(ran);

    // free the processor
    Processor* processorRunningCurrentProcess = stateManager.findProcessorFor(currentFinishedProcess, processors);
    stateManager.freeProcessor(processorRunningCurrentProcess);

    // second condition is when the interval ends with a syscall (even number of intervals)
    if(currentFinishedProcess->get_current_interval() == currentFinishedProcess->get_cpu_execution_intervals().size() - 1 && currentFinishedProcess->get_syscall_intervals().size() < currentFinishedProcess->get_cpu_execution_intervals().size())
    {
        // odd number of syscalls, process is done
        stateManager.makeTerminated(currentFinishedProcess);
        memoryManager.evict(currentFinishedProcess); // free RAM
        stats.recordTermination(currentFinishedProcess->get_process_id(), currentTime, currentFinishedProcess->get_total_cpu_time());
        logger->logEvent(currentTime, "Process " + std::to_string(currentFinishedProcess->get_process_id()) + " terminated");
        // check suspended queue
        loadSuspendedProcesses();
    }
    else // we just finished the cpu burst but before moving to the next interval, we need a syscall
    {
        stateManager.makeSyscall(currentFinishedProcess);
        systemProcess.addSyscall(currentFinishedProcess, currentFinishedProcess->get_syscall_intervals()[currentFinishedProcess->get_current_interval()]);
    
        // eager: blocked processcan be swapped out for waiting suspended ones
        if(params.eagerEviction && memoryManager.hasSuspended()) 
        {
            memoryManager.evict(currentFinishedProcess);

            stats.recordEagerEviction();

            logger->logEvent(currentTime, "Process " + std::to_string(currentFinishedProcess->get_process_id()) + " evicted to make room for suspended process");
        }

        loadSuspendedProcesses();
    }
  
    // we will add the process back to the ready queue in onSyscallDone after the syscall is done and also moving to the next interval

    scheduler.schedule();
}

void Simulation::onSyscallDone(Event& e)
{
    Process* currentSysCallDoneProcess = e.get_process();
    logger->logEvent(currentTime, "Syscall Done: Process " + std::to_string(currentSysCallDoneProcess->get_process_id()));
    
    if(currentSysCallDoneProcess->get_current_interval() == currentSysCallDoneProcess->get_cpu_execution_intervals().size() - 1 && currentSysCallDoneProcess->get_syscall_intervals().size() == currentSysCallDoneProcess->get_cpu_execution_intervals().size())
    {
        // the last interval was a syscall, no cpu burst after, the process is done
        stateManager.makeTerminated(currentSysCallDoneProcess);
        memoryManager.evict(currentSysCallDoneProcess);

        logger->logEvent(currentTime, "Process " + std::to_string(currentSysCallDoneProcess->get_process_id()) + " terminated after completing last syscall");
        stats.recordTermination(currentSysCallDoneProcess->get_process_id(), currentTime, currentSysCallDoneProcess->get_total_cpu_time());

        // check suspended queue
        loadSuspendedProcesses();
    }
    else 
    {
        currentSysCallDoneProcess->set_current_interval(currentSysCallDoneProcess->get_current_interval() + 1);

        if(memoryManager.isInRAM(currentSysCallDoneProcess)) 
        {
            // move to next interval and add back to ready queue
            // evicted during syscall - stays suspended, needs reload
            logger->logEvent(currentTime, "Available RAM: " + std::to_string(memoryManager.getAvailableRAM()));
            logger->logEvent(currentTime, "Process " + std::to_string(currentSysCallDoneProcess->get_process_id()) + " completed syscall and is added back to ready queue for next CPU burst");
            stateManager.makeReady(currentSysCallDoneProcess, currentTime);
            algorithm->addProcess(currentSysCallDoneProcess);
        }
        else
        {
            // evicted during syscall - stays suspended, needs reload
            logger->logEvent(currentTime, "Available RAM: " + std::to_string(memoryManager.getAvailableRAM()));
            logger->logEvent(currentTime, "Process " + std::to_string(currentSysCallDoneProcess->get_process_id()) + " completed syscall but was evicted while waiting, will be reloaded when RAM frees up");
            stateManager.makeSuspended(currentSysCallDoneProcess);  // NOT makeReady
            memoryManager.addSuspended(currentSysCallDoneProcess);
            loadSuspendedProcesses();
        }
    }

    systemProcess.set_noCurrentBatchSyscalls(systemProcess.get_noCurrentBatchSyscalls() - 1); // decrement current batch

    if(systemProcess.get_noCurrentBatchSyscalls() == 0)
    {
        // find processor running system process
        for(auto& processor : processors) 
        {
            if(processor.get_state() == ProcessorState::RUNNING_SYS_PROCESS) 
            {
                stateManager.freeProcessor(&processor);
                break;
            }
        }
        
        // schedule next system process release after it has finished the pending syscalls

        logger->logEvent(currentTime, "Scheduling next System Process Release in " + std::to_string(params.systemRelease) + " time units");
        Event nextRelease(EventType::SYSPROCESS_RELEASE, 
                                currentTime + params.systemRelease, nullptr, true);
        eventQueue.push(nextRelease);
    }

    scheduler.schedule();
}

void Simulation::onAgingPreempt(Event& e)
{
    if(!algorithm->supportsAging()) return;

    if(e.get_version() == UINT_MAX) // retry event
    {
        if(!scheduler.getHasPendingAgingRetry() || scheduler.getPendingAgingRetryTime() != currentTime)
        {
            return;
        }

        scheduler.setHasPendingAgingRetry(false);
        scheduler.setPendingAgingRetryTime(UINT_MAX);
    }

    logger->logEvent(currentTime, "Aging Preempt Check");

    // the waiting process that triggered this event was just a hint/best candidate when the event was created, we need to check again if it's still the best candidate because the situation might have changed
    Process* bestWaitingProcess = algorithm->getBestCandidate(currentTime);
    if(bestWaitingProcess == nullptr) 
    {
        logger->logEvent(currentTime, "No waiting process for aging preemption");
        return;
    }
    
    // find worst running process
    Processor* processorWithWorstRunningProcess = nullptr;
    for(auto& processor : processors) 
    {
        if(processor.get_state() == ProcessorState::RUNNING_USER_PROCESS) 
        {
            if(currentTime - processor.get_currentProcess()->get_start_time() >= params.minRunTime)
            {
                if(processorWithWorstRunningProcess == nullptr || processor.get_currentProcess()->get_priority() > processorWithWorstRunningProcess->get_currentProcess()->get_priority())
                {
                    processorWithWorstRunningProcess = &processor;
                }
            }
        }
    }

    if(processorWithWorstRunningProcess == nullptr) 
    {
        logger->logEvent(currentTime, "No running process eligible for aging preemption (cooldown filter with minRunTime). We need to reschudule the aging event for the soonest cooldown end time among running processes.");
        
        //  all running processes (if any exist) are in cooldown
        // find earliest cooldown expiry
        unsigned long long earliestCooldown = ULLONG_MAX;
        for(auto& processor : processors)
        {
            if(processor.get_state() == ProcessorState::RUNNING_USER_PROCESS) 
            {
                unsigned long long cooldownEnd = processor.get_currentProcess()->get_start_time() + params.minRunTime;
                earliestCooldown = std::min(earliestCooldown, cooldownEnd);
            }
        }
        
        if(earliestCooldown != ULLONG_MAX) 
        {
            if(scheduler.getHasPendingAgingRetry() && scheduler.getPendingAgingRetryTime() <= earliestCooldown)
            {
                return;
            }

            scheduler.setHasPendingAgingRetry(true);
            scheduler.setPendingAgingRetryTime(earliestCooldown);

            Event retryEvent(EventType::AGING_PREEMPT, earliestCooldown, bestWaitingProcess, false, UINT_MAX);
            eventQueue.push(retryEvent);
        }

        return;
    }
    
    Process* running = processorWithWorstRunningProcess->get_currentProcess();

    // calculate current effective priority of waiting
    int effectiveWaiting = (int)bestWaitingProcess->get_priority() - 
        (int)((currentTime - bestWaitingProcess->get_start_waiting_time_in_ready_queue()) / params.agingInterval);
    if(effectiveWaiting < 1) effectiveWaiting = 1;
    
    // delta filter — difference must be significant
    if((int)running->get_priority() - effectiveWaiting < params.agingDelta) 
    {
        logger->logEvent(currentTime, "Aging Preempt Delta Check Failed: Effective Waiting Priority = " + std::to_string(effectiveWaiting) + " is not better than Running Process Priority = " + std::to_string(running->get_priority()));
        return;
    }

    unsigned int ran = currentTime - running->get_start_time();
    running->add_cpu_time(ran);
    stats.addBusyTime(ran);
        
    // preempt
    stateManager.changeOnPreemption(running, currentTime);
    
    stateManager.freeProcessor(processorWithWorstRunningProcess);
    
    algorithm->addProcess(running);
    
    // set affinity so waiting process gets this exact CPU
    bestWaitingProcess->set_last_processor_id(processorWithWorstRunningProcess->get_processor_id());
    
    // schedule() will pick waiting process via affinity
    scheduler.schedule();
}

void Simulation::onDiskLoadDone(Event& e)
{
    logger->logEvent(currentTime, "Disk Load Done: Process " + std::to_string(e.get_process()->get_process_id()));
    Process* process = e.get_process();
    
    // load into RAM
    memoryManager.finalizeLoad(process, currentTime); // RAM already reserved

    // delete from suspendedQueue
    memoryManager.deleteSuspendedProcess(process);
    
    // reset waiting time to now - aging only counts time in ready queue
    stateManager.makeReady(process, currentTime);

        logger->logEvent(currentTime, "makeReady pid=" + std::to_string(process->get_process_id()) +
        " start_waiting set to " + std::to_string(process->get_start_waiting_time_in_ready_queue()));

    
    // notify disk controller - starts next in ioQueue if any
    diskController.onTransferDone(process, currentTime, [this](Event e) 
    {
        eventQueue.push(e);
    });
    
    // check suspended queue - load whatever fits
    loadSuspendedProcesses();
        
    // add to ready queue and schedule
    algorithm->addProcess(process);
    scheduler.schedule();
}

void Simulation::onSysProcessRelease(Event& e)
{
    logger->logEvent(currentTime, "System Process Release");

    systemProcess.set_waiting(true);
    scheduler.schedule();
}