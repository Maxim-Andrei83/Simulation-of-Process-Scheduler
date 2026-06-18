#pragma once
#include <vector>

enum class ProcessState
{
    READY,
    RUNNING,
    SUSPENDED,
    TERMINATED,
    ON_SYSCALL,
    LOADING
};

class Process
{ 
    public:
        Process(unsigned int process_id, unsigned long long release_time, unsigned int ram_memory, const std::vector<unsigned int>& cpu_execution_intervals, const std::vector<unsigned int>& syscall_intervals, unsigned int priority = 0)
            : process_id(process_id), release_time(release_time), ram_memory(ram_memory), cpu_execution_intervals(cpu_execution_intervals), syscall_intervals(syscall_intervals), priority(priority), state(ProcessState::READY), current_interval(0), remaining_time(cpu_execution_intervals[0]), last_processor_id(-1), in_ram(false), start_time(0), schedule_version(0), start_waiting_time_in_ready_queue(0), visited(false) {}

        unsigned int get_process_id() const { return process_id; }
        unsigned long long get_release_time() const { return release_time; }
        unsigned int get_ram_memory() const { return ram_memory; }
        const std::vector<unsigned int>& get_cpu_execution_intervals() const { return cpu_execution_intervals; }
        const std::vector<unsigned int>& get_syscall_intervals() const { return syscall_intervals; }
        ProcessState get_state() const { return state; }
        void set_state(ProcessState new_state) { state = new_state; }
        unsigned int get_priority() const { return priority; }
        void set_priority(unsigned int new_priority) { priority = new_priority; }

        int get_current_interval() const { return current_interval; }
        void set_current_interval(int interval) { current_interval = interval; }
        unsigned int get_remaining_time() const { return remaining_time; }
        void set_remaining_time(unsigned int time) { remaining_time = time; }
        int get_last_processor_id() const { return last_processor_id; }
        void set_last_processor_id(int processor_id) { last_processor_id = processor_id; }
        bool is_in_ram() const { return in_ram; }
        void set_in_ram(bool in_ram_status) { in_ram = in_ram_status; }
        unsigned long long get_start_time() const { return start_time; }
        void set_start_time(unsigned long long time) { start_time = time; }
        unsigned int get_schedule_version() { return schedule_version; }
        void set_schedule_version(unsigned int scheduleV) { schedule_version = scheduleV; }
        unsigned long long get_start_waiting_time_in_ready_queue() const { return start_waiting_time_in_ready_queue; }
        void set_start_waiting_time_in_ready_queue(unsigned long long time) { start_waiting_time_in_ready_queue = time; }
        unsigned long long get_loaded_into_ram_time() const { return loadedIntoRAMTime; }
        void set_loaded_into_ram_time(unsigned long long time) { loadedIntoRAMTime = time; }
        bool get_visited() const { return visited; }
        void set_visited(bool v) { visited = v; }
        unsigned int get_total_cpu_time() const { return totalCpuTime; }
        void add_cpu_time(unsigned int t) { totalCpuTime += t; }

    private:
        unsigned int process_id;
        unsigned long long release_time;
        unsigned int ram_memory;
        std::vector<unsigned int> cpu_execution_intervals;
        std::vector<unsigned int> syscall_intervals;
        unsigned int priority; // for priority scheduling, default 0 for non-priority

        unsigned long long start_time;  // when process got CPU
        ProcessState state;
        int current_interval;      // which interval is currently executing
        unsigned int remaining_time; // remaining time in current interval
        int last_processor_id;     // for affinity rule
        bool in_ram;               // is process currently in RAM
        unsigned long long loadedIntoRAMTime = 0; // for min residency time in ready queue or in on_syscall state

        unsigned int schedule_version;
        unsigned long long start_waiting_time_in_ready_queue; // for aging mechanism
        bool visited; // for Sieve policy
        unsigned int totalCpuTime = 0; // for statistics
};