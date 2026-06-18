#pragma once

#include "Process.hpp"

enum class EventType
{
    PROCESS_RELEASE,
    INTERVAL_DONE,
    QUANTUM_EXPIRE,
    SYSCALL_DONE,
    SYSPROCESS_RELEASE,
    LOAD_FROM_DISK_DONE,
    AGING_PREEMPT
};


class Event
{
    public:
        Event(EventType type, unsigned long long time, Process* process = nullptr, bool is_system = false, unsigned int version = 0) : type(type), time(time), is_system_process(is_system), process(process), version(version) {}

        EventType get_type() const { return type; }
        unsigned long long get_time() const { return time; }

        bool operator>(const Event& other) const
        {
            if(time != other.time)
            {
                return time > other.time;
            }

            if(eventPriority(type) != eventPriority(other.type))
            {
                return eventPriority(type) > eventPriority(other.type);
            }

            return this->get_process()->get_process_id() > other.process->get_process_id();
        }

        bool get_is_system_process() const { return is_system_process; }
        void set_is_system_process(bool is_sys) { is_system_process = is_sys; }
        Process* get_process() const { return process; }
        void set_process(Process* proc) { process = proc; }
        unsigned int get_version() { return version; }

    private:
        EventType type;
        unsigned long long time; // Time at which the event occurs
        bool is_system_process;
        Process* process; // Pointer to the associated process

        unsigned int version;


        int eventPriority(EventType type) const
        {
            switch(type)
            {
                case EventType::SYSCALL_DONE:        return 0;
                case EventType::LOAD_FROM_DISK_DONE: return 0;
                case EventType::SYSPROCESS_RELEASE:  return 1;
                case EventType::PROCESS_RELEASE:     return 2;
                case EventType::INTERVAL_DONE:       return 3;
                case EventType::AGING_PREEMPT:       return 3;
                case EventType::QUANTUM_EXPIRE:      return 4;
                default: return 5;
            }
        }
};
