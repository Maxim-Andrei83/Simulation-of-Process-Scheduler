#include "SchedulerMock.hpp"

extern std::unique_ptr<SchedulerMock> g_schedulerMock;

void Scheduler::setEventCallback(std::function<void(Event)> cb) 
{
    g_schedulerMock->setEventCallback_mock(cb);
}
void Scheduler::setSystemProcessCallback(std::function<SystemProcess&()> cb) 
{
    g_schedulerMock->setSystemProcessCallback_mock(cb);
}
void Scheduler::setProcessorsCallback(std::function<std::vector<Processor>&()> cb) 
{
    g_schedulerMock->setProcessorsCallback_mock(cb);
}
void Scheduler::setCurrentTimeCallback(std::function<unsigned long long()> cb) 
{
    g_schedulerMock->setCurrentTimeCallback_mock(cb);
}
void Scheduler::setProcessesCallback(std::function<std::vector<Process>&()> cb) 
{
    g_schedulerMock->setProcessesCallback_mock(cb);
}
void Scheduler::scheduleAgingPreemption() 
{
    g_schedulerMock->scheduleAgingPreemption_mock();
}
bool Scheduler::schedule() 
{
    return g_schedulerMock->schedule_mock();
}
bool Scheduler::getHasPendingAgingRetry()
{
    return g_schedulerMock->getHasPendingAgingRetry_mock();
}
void Scheduler::setHasPendingAgingRetry(bool value)
{
    g_schedulerMock->setHasPendingAgingRetry_mock(value);
}
unsigned long long Scheduler::getPendingAgingRetryTime()
{
    return g_schedulerMock->getPendingAgingRetryTime_mock();
}
void Scheduler::setPendingAgingRetryTime(unsigned long long value)
{
    g_schedulerMock->setPendingAgingRetryTime_mock(value);
}
