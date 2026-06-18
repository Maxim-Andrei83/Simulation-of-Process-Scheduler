#pragma once

#include "Process.hpp"
#include <vector>

class SystemProcess {
public:
    SystemProcess(int period);

    void addSyscall(Process* p, unsigned int duration);
    bool hasPendingSyscalls() const;
    std::pair<Process*, unsigned int> getNextSysCall();

    bool get_waiting() const;
    void set_waiting(bool wait_status);
    int get_period() const;
    unsigned int get_noCurrentBatchSyscalls() const;
    void set_noCurrentBatchSyscalls(unsigned int count);

private:
    int period;
    bool waiting;
    unsigned int noCurrentBatchSyscalls;
    std::vector<std::pair<Process*, unsigned int>> pendingSyscalls; 
    // process + syscall duration
};