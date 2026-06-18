#include "../inc/Scheduler.hpp"

void Scheduler::setEventCallback(std::function<void(Event)> callback) 
{
    pushEvent = callback;
}

void Scheduler::setSystemProcessCallback(std::function<SystemProcess&()> callback) 
{
    getSystemProcess = callback;
}

void Scheduler::setProcessorsCallback(std::function<std::vector<Processor>&()> callback) 
{
    getProcessors = callback;
}

void Scheduler::setCurrentTimeCallback(std::function<unsigned long long()> callback) 
{
    getCurrentTime = callback;
}

void Scheduler::setProcessesCallback(std::function<std::vector<Process>&()> callback) 
{
    getProcesses = callback;
}

bool Scheduler::getHasPendingAgingRetry() { return hasPendingAgingRetry; }
void Scheduler::setHasPendingAgingRetry(bool value) { hasPendingAgingRetry = value; }
unsigned long long Scheduler::getPendingAgingRetryTime() { return pendingAgingRetryTime; }
void Scheduler::setPendingAgingRetryTime(unsigned long long value) { pendingAgingRetryTime = value; }


void Scheduler::scheduleAgingPreemption()
{
    if(!algorithm->supportsAging()) return;

    if(algorithm->isEmpty())
        return;

    unsigned long long currentTime = getCurrentTime();
    std::vector<Processor>& processors = getProcessors();

    // find worst running process
    Processor* processorWithWorstRunningProcess = nullptr;
    unsigned long long earliestCooldown = ULLONG_MAX;
    for(auto& processor : processors)  
    {
        if(processor.get_state() == ProcessorState::RUNNING_USER_PROCESS) 
        {
            // in case all running processes (if any exist) are in cooldown
            // find earliest cooldown expiry
            unsigned long long cooldownEnd = processor.get_currentProcess()->get_start_time() + params.minRunTime;
            earliestCooldown = std::min(earliestCooldown, cooldownEnd);

            if(currentTime - processor.get_currentProcess()->get_start_time() >= params.minRunTime) // cooldown filter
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
        logger->logEvent(currentTime, "[scheduleAgingPreemption] No running process to be fit for aging preemption");
        
        if(earliestCooldown != ULLONG_MAX) 
        {
            if(hasPendingAgingRetry && pendingAgingRetryTime <= earliestCooldown) // to avoid multiple retries events
                return;

            Process* marker = algorithm->getBestCandidate(currentTime);

            if(marker != nullptr)
            {
                hasPendingAgingRetry = true;
                pendingAgingRetryTime = earliestCooldown;

                Event retryEvent(EventType::AGING_PREEMPT, earliestCooldown, marker, false, UINT_MAX); 
                pushEvent(retryEvent);
            }
        }
        return;
    }


    // calculate EXACT preemption time
    Process* running = processorWithWorstRunningProcess->get_currentProcess();

    auto [agingCandidate, agingTime] = algorithm->getNextAgingPreemptionCandidate(currentTime, running, params.agingDelta, params.agingInterval);

    if(agingCandidate == nullptr)
    {
        logger->logEvent(currentTime, "[scheduleAgingPreemption] No future aging candidate found");
        return;
    }

    unsigned long long cooldownEnd = running->get_start_time() + params.minRunTime;
    unsigned long long preemptTime = std::max(agingTime, cooldownEnd);    


    // unsigned long long preemptTime = calculateAgingPreemptTime(bestWaitingProcess, processorWithWorstRunningProcess->get_currentProcess());

    agingCandidate->set_schedule_version(agingCandidate->get_schedule_version() + 1); // invalidate any existing pending aging events for this process
    
    logger->logEvent(currentTime, "[scheduleAgingPreemption] Scheduling aging preemption event for Process " + std::to_string(agingCandidate->get_process_id()) + " at time " + std::to_string(preemptTime));
    Event agingEvent(EventType::AGING_PREEMPT, preemptTime, agingCandidate, false, agingCandidate->get_schedule_version());
    pushEvent(agingEvent);
}

bool Scheduler::schedule()
{
    unsigned long long currentTime = getCurrentTime();
    std::vector<Processor>& processors = getProcessors();
    SystemProcess& systemProcess = getSystemProcess();
    std::vector<Process>& processes = getProcesses();

    logger->logEvent(currentTime, "[schedule] Scheduling");

    // 1. find a free processor
    auto freeProcessor = std::find_if(processors.begin(), processors.end(), [](const Processor& proc){ return proc.check_is_idle(); });
    if(freeProcessor == processors.end()) 
    {
        logger->logEvent(currentTime, "[schedule] No free processor available");
        scheduleAgingPreemption(); // only for aging algorithm
        return false;
    }

    // check system process first
    if(systemProcess.get_waiting() == true) 
    {
        logger->logEvent(currentTime, "[schedule] Scheduling System Process");
        systemProcess.set_waiting(false);

        if(!systemProcess.hasPendingSyscalls()) 
        {
            logger->logEvent(currentTime, "[schedule] No pending syscalls for system process");
            // nothing to do, schedule next release immediately
            // if  all processes are terminated, we stop the system process 
            bool allDone = std::all_of(processes.begin(), processes.end(), 
            [](const Process& p){ return p.get_state() == ProcessState::TERMINATED; });

            if(!allDone) 
            {        
                // schedule next system process release
                pushEvent(Event(EventType::SYSPROCESS_RELEASE, currentTime + params.systemRelease, nullptr, true));
            }
            // continue to user processes
        } 
        else 
        {
            logger->logEvent(currentTime, "[schedule] Scheduling System Process with pending syscalls");
            
            freeProcessor->set_currentProcess(nullptr); // processor busy with sysprocess
            freeProcessor->set_state(ProcessorState::RUNNING_SYS_PROCESS);

            // create event for each syscall done
            unsigned int time = currentTime;
            auto syscallInfo = systemProcess.getNextSysCall();
            while(syscallInfo.first != nullptr) 
            {
                time += syscallInfo.second;
                pushEvent(Event(EventType::SYSCALL_DONE, time, syscallInfo.first, true));
                syscallInfo = systemProcess.getNextSysCall();
            }

            // find another free processor if current one is busy with sys process
            freeProcessor = std::find_if(processors.begin(), processors.end(), [](const Processor& proc){ return proc.check_is_idle(); });
            if(freeProcessor == processors.end()) 
            {
                logger->logEvent(currentTime, "[schedule] No free processor available");
                return false;
            }
        }
    }

    // 2. if ready queue empty - return
    if(algorithm->isEmpty()) 
    {
        logger->logEvent(currentTime, "[schedule] Ready queue is empty");
        return false;
    }
    
    // 3. pick process from the ready queue
    Process* p = algorithm->getNext(currentTime);
    logger->logEvent(currentTime, "[schedule] Scheduling User Process: Process " + std::to_string(p->get_process_id()));
    // 4. find best processor (affinity rule)
    Processor* chosenProcessor = nullptr;
    if(p->get_last_processor_id() != -1) 
    {
        auto affinityIt = std::find_if(processors.begin(), processors.end(), [&](const Processor& proc)
        { 
            return proc.get_processor_id() == p->get_last_processor_id() && proc.check_is_idle(); 
        });

        if(affinityIt != processors.end()) 
        {
            chosenProcessor = &(*affinityIt);
        }
        else 
        { // affinity processor not free, use any free processor
            chosenProcessor = &(*freeProcessor);
        }
    }
    else 
    {
        chosenProcessor = &(*freeProcessor); // no affinity, use any free processor
    }
    
    // 5. assign process to processor
    logger->logEvent(currentTime, "[schedule] Assigning Process " + std::to_string(p->get_process_id()) + " to Processor " + std::to_string(chosenProcessor->get_processor_id()));
    stateManager.makeRunning(p, chosenProcessor, currentTime);

    // for statistics
    stats.recordFirstDispatch(p->get_process_id(), currentTime);
    stats.recordContextSwitch();
    stats.recordResidentDispatch(); // dispatched while resident - hit

    memoryManager.onProcessUsed(p); // hit: LRU bumps recency, SIEVE sets visited bit

    // 6. set remaining_time if first time on this interval
    if(p->get_remaining_time() == 0) 
    {
        logger->logEvent(currentTime, "[schedule] Setting remaining time for Process " + std::to_string(p->get_process_id()));
        int currentInterval = p->get_current_interval();
        p->set_remaining_time(p->get_cpu_execution_intervals()[currentInterval]);
    }
    
    // 7. create event
    if(algorithm->usesQuantum() && p->get_remaining_time() > params.timeSlice) 
    {
        logger->logEvent(currentTime, "[schedule] Scheduling with Quantum Expire event in " + std::to_string(params.timeSlice) + " time units");
        pushEvent(Event(EventType::QUANTUM_EXPIRE, currentTime + params.timeSlice, p, false, p->get_schedule_version()));
    }
    else 
    {
        logger->logEvent(currentTime, "[schedule] Scheduling with Interval Done event in " + std::to_string(p->get_remaining_time()) + " time units");
        pushEvent(Event(EventType::INTERVAL_DONE, currentTime + p->get_remaining_time(), p, false, p->get_schedule_version()));
    }

    scheduleAgingPreemption(); // only for aging algorithm
    return true;
}