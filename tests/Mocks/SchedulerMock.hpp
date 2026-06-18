#pragma once
#include <gmock/gmock.h>
#include "../../inc/Event.hpp"
#include "../../inc/SystemProcess.hpp"
#include "../../inc/Processor.hpp"
#include "../../inc/Process.hpp"
#include "../../inc/Scheduler.hpp"
#include <functional>
#include <vector>
#include <memory>

class SchedulerMock 
{
public:
    MOCK_METHOD(bool, schedule_mock, ());
    MOCK_METHOD(void, scheduleAgingPreemption_mock, ());
    MOCK_METHOD(void, setEventCallback_mock, (std::function<void(Event)>));
    MOCK_METHOD(void, setSystemProcessCallback_mock, (std::function<SystemProcess&()>));
    MOCK_METHOD(void, setProcessorsCallback_mock, (std::function<std::vector<Processor>&()>));
    MOCK_METHOD(void, setCurrentTimeCallback_mock, (std::function<unsigned long long()>));
    MOCK_METHOD(void, setProcessesCallback_mock, (std::function<std::vector<Process>&()>));
    MOCK_METHOD(bool, getHasPendingAgingRetry_mock, ());
    MOCK_METHOD(void, setHasPendingAgingRetry_mock, (bool));
    MOCK_METHOD(unsigned long long, getPendingAgingRetryTime_mock, ());
    MOCK_METHOD(void, setPendingAgingRetryTime_mock, (unsigned long long));
};
