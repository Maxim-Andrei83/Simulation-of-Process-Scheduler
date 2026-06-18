#include "../inc/SystemProcess.hpp"

SystemProcess::SystemProcess(int period) : period(period), waiting(false), noCurrentBatchSyscalls(0) {}

void SystemProcess::addSyscall(Process* p, unsigned int duration) 
{
    pendingSyscalls.push_back(std::pair<Process*, unsigned int>{p, duration});
}

bool SystemProcess::hasPendingSyscalls() const 
{
    return !pendingSyscalls.empty();
}

std::pair<Process*, unsigned int> SystemProcess::getNextSysCall() 
{
    if(!pendingSyscalls.empty()) 
    {
        auto syscallInfo = pendingSyscalls.front();
        pendingSyscalls.erase(pendingSyscalls.begin());
        noCurrentBatchSyscalls++;
        return syscallInfo;
    }
    return std::pair<Process*, unsigned int>{nullptr, 0};
}

bool SystemProcess::get_waiting() const { return waiting; }
void SystemProcess::set_waiting(bool wait_status) { waiting = wait_status; }
int SystemProcess::get_period() const { return period; }
unsigned int SystemProcess::get_noCurrentBatchSyscalls() const { return noCurrentBatchSyscalls; }
void SystemProcess::set_noCurrentBatchSyscalls(unsigned int c) { noCurrentBatchSyscalls = c; }

