#include "../inc/StateManager.hpp"

void StateManager::makeReady(Process* process, unsigned long long currentTime) 
{
    process->set_state(ProcessState::READY);
    process->set_start_waiting_time_in_ready_queue(currentTime);
}

void StateManager::makeRunning(Process* process, Processor* processor, unsigned long long currentTime) 
{
    process->set_state(ProcessState::RUNNING);
    process->set_last_processor_id(processor->get_processor_id());
    process->set_start_time(currentTime);
    process->set_start_waiting_time_in_ready_queue(0);
    processor->set_currentProcess(process);
    processor->set_state(ProcessorState::RUNNING_USER_PROCESS);
}

void StateManager::makeTerminated(Process* process) 
{
    process->set_state(ProcessState::TERMINATED);
}

void StateManager::changeOnPreemption(Process* p, unsigned long long currentTime) 
{
    unsigned int ranFor = currentTime - p->get_start_time();
    p->set_remaining_time(p->get_remaining_time() - ranFor);
    p->set_schedule_version(p->get_schedule_version() + 1);
    makeReady(p, currentTime);
}

void StateManager::makeSyscall(Process* process) 
{
    process->set_state(ProcessState::ON_SYSCALL);
}

void StateManager::freeProcessor(Processor* processor) 
{
    processor->set_currentProcess(nullptr);
    processor->set_state(ProcessorState::IDLE);
}

void StateManager::makeSuspended(Process* process) 
{
    process->set_state(ProcessState::SUSPENDED);
    process->set_in_ram(false);
}

Processor* StateManager::findProcessorFor(Process* process, std::vector<Processor>& processors) 
{
    for(auto& processor : processors) 
    {
        if(processor.get_currentProcess() && 
           processor.get_currentProcess()->get_process_id() == process->get_process_id()) {
            return &processor;
        }
    }

    return nullptr;
}