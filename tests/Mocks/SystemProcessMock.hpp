#pragma once
#include <gmock/gmock.h>
#include "../../inc/Process.hpp"
#include "../../inc/SystemProcess.hpp"
#include <utility>

class SystemProcessMock 
{
public:
    MOCK_METHOD(void, addSyscall_mock, (Process* p, unsigned int duration));
    MOCK_METHOD(bool, hasPendingSyscalls_mock, (), (const));
    MOCK_METHOD((std::pair<Process*, unsigned int>), getNextSysCall_mock, ());
    MOCK_METHOD(bool, get_waiting_mock, (), (const));
    MOCK_METHOD(void, set_waiting_mock, (bool wait_status));
    MOCK_METHOD(int, get_period_mock, (), (const));
    MOCK_METHOD(unsigned int, get_noCurrentBatchSyscalls_mock, (), (const));
    MOCK_METHOD(void, set_noCurrentBatchSyscalls_mock, (unsigned int count));
    MOCK_METHOD(void, ctor_mock, (int period));
};

