#include "./StatisticsMock.hpp"
#include <memory>

extern std::unique_ptr<StatisticsMock> g_statisticsMock;

Statistics::Statistics(unsigned int numProcessors) : numProcessors(numProcessors) {}

void Statistics::recordRelease(int pid, unsigned long long t) { g_statisticsMock->recordRelease_mock(pid, t); }
void Statistics::recordFirstDispatch(int pid, unsigned long long t) { g_statisticsMock->recordFirstDispatch_mock(pid, t); }
void Statistics::recordTermination(int pid, unsigned long long c, unsigned int cpu) { g_statisticsMock->recordTermination_mock(pid, c, cpu); }
void Statistics::recordResidentDispatch() { g_statisticsMock->recordResidentDispatch_mock(); }
void Statistics::recordSwapIn() { g_statisticsMock->recordSwapIn_mock(); }
void Statistics::recordPolicyEviction() { g_statisticsMock->recordPolicyEviction_mock(); }
void Statistics::recordEagerEviction() { g_statisticsMock->recordEagerEviction_mock(); }
void Statistics::report(const std::string& a, const std::string& p, const std::string& j) { g_statisticsMock->report_mock(a, p, j); }
void Statistics::addBusyTime(unsigned int t) { g_statisticsMock->addBusyTime_mock(t); }
void Statistics::recordContextSwitch() { g_statisticsMock->recordContextSwitch_mock(); }
void Statistics::setEndTime(unsigned long long t) { g_statisticsMock->setEndTime_mock(t); }

double Statistics::getAvgWaiting() const { return g_statisticsMock->getAvgWaiting_mock(); }
double Statistics::getAvgTurnaround() const { return g_statisticsMock->getAvgTurnaround_mock(); }
double Statistics::getAvgResponse() const { return g_statisticsMock->getAvgResponse_mock(); }
double Statistics::getCpuUtilization() const { return g_statisticsMock->getCpuUtilization_mock(); }
double Statistics::getThroughput() const { return g_statisticsMock->getThroughput_mock(); }
double Statistics::getResidencyRatio() const { return g_statisticsMock->getResidencyRatio_mock(); }
unsigned int Statistics::getResidentDispatches() const { return g_statisticsMock->getResidentDispatches_mock(); }
unsigned int Statistics::getSwapIns() const { return g_statisticsMock->getSwapIns_mock(); }
unsigned int Statistics::getPolicyEvictions() const { return g_statisticsMock->getPolicyEvictions_mock(); }
unsigned int Statistics::getEagerEvictions() const { return g_statisticsMock->getEagerEvictions_mock(); }
unsigned int Statistics::getTerminatedCount() const { return g_statisticsMock->getTerminatedCount_mock(); }
unsigned long long Statistics::getTotalBusyTime() const { return g_statisticsMock->getTotalBusyTime_mock(); }
unsigned long long Statistics::getEndTime() const { return g_statisticsMock->getEndTime_mock(); }
unsigned int Statistics::getContextSwitches() const { return g_statisticsMock->getContextSwitches_mock(); }