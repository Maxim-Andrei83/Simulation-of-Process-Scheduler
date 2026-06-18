#pragma once
#include <gmock/gmock.h>
#include "../../inc/Process.hpp"
#include "../../inc/Processor.hpp"
#include <vector>
#include "../../inc/StateManager.hpp"

class StateManagerMock 
{
public:
    MOCK_METHOD(void, makeReady_mock, (Process* p, unsigned long long currentTime));
    MOCK_METHOD(void, makeRunning_mock, (Process* p, Processor* proc, unsigned long long currentTime));
    MOCK_METHOD(void, makeTerminated_mock, (Process* p));
    MOCK_METHOD(void, makeSyscall_mock, (Process* p));
    MOCK_METHOD(void, changeOnPreemption_mock, (Process* p, unsigned long long currentTime));
    MOCK_METHOD(void, makeSuspended_mock, (Process* process));
    MOCK_METHOD(void, freeProcessor_mock, (Processor* proc));
    MOCK_METHOD(Processor*, findProcessorFor_mock, (Process* p, std::vector<Processor>& processors));
};
