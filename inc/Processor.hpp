#pragma once

#include "Process.hpp"

enum class ProcessorState 
{
    IDLE,
    RUNNING_USER_PROCESS,
    RUNNING_SYS_PROCESS
};

class Processor
{
    public:
        Processor(int id) : processor_id(id), currentProcess(nullptr) {}

        int get_processor_id() const { return processor_id; }

        Process* get_currentProcess() const { return currentProcess; }
        void set_currentProcess(Process* process) { currentProcess = process; }
        void set_state(ProcessorState s) { state = s; }
        ProcessorState get_state() const { return state; }

        bool check_is_idle() const { return (state == ProcessorState::IDLE); }

    private:
        int processor_id;
        Process* currentProcess;  // nullptr if idle
        ProcessorState state;
};