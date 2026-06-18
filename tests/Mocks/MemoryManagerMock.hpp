#pragma once
#include <gmock/gmock.h>
#include "../../inc/Process.hpp"
#include "../../inc/ReplacementPolicy.hpp"
#include "../../inc/MemoryManager.hpp"
#include <vector>

class MemoryManagerMock 
{
public:
    MOCK_METHOD(bool, canFit_mock, (Process* p), (const));
    MOCK_METHOD(void, load_mock, (Process* p, unsigned long long currentTime));
    MOCK_METHOD(void, reserve_mock, (Process* p));
    MOCK_METHOD(void, finalizeLoad_mock, (Process* p, unsigned long long currentTime));
    MOCK_METHOD(void, evict_mock, (Process* p));
    MOCK_METHOD(Process*, getVictim_mock, (unsigned long long currentTime));
    MOCK_METHOD(void, onProcessUsed_mock, (Process* p));
    MOCK_METHOD(unsigned int, getAvailableRAM_mock, (), (const));
    MOCK_METHOD(bool, isInRAM_mock, (Process* p), (const));
    MOCK_METHOD(bool, hasSuspended_mock, (), (const));
    MOCK_METHOD(Process*, getSuspended_mock, ());
    MOCK_METHOD(void, addSuspended_mock, (Process* p));
    MOCK_METHOD(std::vector<Process*>, getProcessesThatFit_mock, ());
    MOCK_METHOD(void, ctor_mock, (unsigned int totalRAM, ReplacementPolicy* policy));
    MOCK_METHOD(void, deleteSuspendedProcess_mock, (Process* p));
};
