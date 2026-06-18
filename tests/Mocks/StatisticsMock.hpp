#pragma once
#include <gmock/gmock.h>
#include <string>
#include "../../inc/Statistics.hpp"

class StatisticsMock 
{
public:
    MOCK_METHOD(void, recordRelease_mock, (int pid, unsigned long long releaseTime));
    MOCK_METHOD(void, recordFirstDispatch_mock, (int pid, unsigned long long time));
    MOCK_METHOD(void, recordTermination_mock, (int pid, unsigned long long completionTime, unsigned int totalCpuTime));
    MOCK_METHOD(void, recordResidentDispatch_mock, ());
    MOCK_METHOD(void, recordSwapIn_mock, ());
    MOCK_METHOD(void, recordPolicyEviction_mock, ());
    MOCK_METHOD(void, recordEagerEviction_mock, ());
    MOCK_METHOD(void, setEndTime_mock, (unsigned long long t));
    MOCK_METHOD(void, report_mock, (const std::string& algorithmName, const std::string& policyName, const std::string& jsonPath));
    MOCK_METHOD(void, addBusyTime_mock, (unsigned int t));
    MOCK_METHOD(void, recordContextSwitch_mock, ());
    MOCK_METHOD(double, getAvgWaiting_mock, (), (const));
    MOCK_METHOD(double, getAvgTurnaround_mock, (), (const));
    MOCK_METHOD(double, getAvgResponse_mock, (), (const));
    MOCK_METHOD(double, getCpuUtilization_mock, (), (const));
    MOCK_METHOD(double, getThroughput_mock, (), (const));
    MOCK_METHOD(double, getResidencyRatio_mock, (), (const));
    MOCK_METHOD(unsigned int, getResidentDispatches_mock, (), (const));
    MOCK_METHOD(unsigned int, getSwapIns_mock, (), (const));
    MOCK_METHOD(unsigned int, getPolicyEvictions_mock, (), (const));
    MOCK_METHOD(unsigned int, getEagerEvictions_mock, (), (const));
    MOCK_METHOD(unsigned int, getTerminatedCount_mock, (), (const));
    MOCK_METHOD(unsigned long long, getTotalBusyTime_mock, (), (const));
    MOCK_METHOD(unsigned long long, getEndTime_mock, (), (const));
    MOCK_METHOD(unsigned int, getContextSwitches_mock, (), (const));
    MOCK_METHOD(void, ctor_mock, (unsigned int numProcessors));
};