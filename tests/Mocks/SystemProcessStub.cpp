#include "SystemProcessMock.hpp"
#include <memory>

extern std::unique_ptr<SystemProcessMock> g_systemProcessMock;

void SystemProcess::addSyscall(Process* p, unsigned int duration) 
{
    g_systemProcessMock->addSyscall_mock(p, duration);
}
bool SystemProcess::hasPendingSyscalls() const 
{
    return g_systemProcessMock->hasPendingSyscalls_mock();
}
std::pair<Process*, unsigned int> SystemProcess::getNextSysCall() 
{
    return g_systemProcessMock->getNextSysCall_mock();
}
SystemProcess::SystemProcess(int period) : period(period), waiting(false), noCurrentBatchSyscalls(0)
{
    g_systemProcessMock->ctor_mock(period);
}
bool SystemProcess::get_waiting() const
{
    return g_systemProcessMock->get_waiting_mock();
}
void SystemProcess::set_waiting(bool w) 
{
    g_systemProcessMock->set_waiting_mock(w);
}
int SystemProcess::get_period() const 
{
    return g_systemProcessMock->get_period_mock();
}
unsigned int SystemProcess::get_noCurrentBatchSyscalls() const 
{
    return g_systemProcessMock->get_noCurrentBatchSyscalls_mock();
}
void SystemProcess::set_noCurrentBatchSyscalls(unsigned int c) 
{
    g_systemProcessMock->set_noCurrentBatchSyscalls_mock(c);
}