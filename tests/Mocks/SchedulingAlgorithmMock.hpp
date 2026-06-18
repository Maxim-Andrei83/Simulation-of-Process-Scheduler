#pragma once
#include <gmock/gmock.h>
#include "../../inc/SchedulingAlgorithm.hpp"

class SchedulingAlgorithmMock : public SchedulingAlgorithm 
{
public:
    MOCK_METHOD(void, addProcess, (Process* p), (override));
    MOCK_METHOD(Process*, getNext, (unsigned long long currentTime), (override));
    MOCK_METHOD(bool, isEmpty, (), (const, override));
    MOCK_METHOD(std::string, getName, (), (const, override));
    MOCK_METHOD(bool, usesQuantum, (), (const, override));
    MOCK_METHOD(Processor*, shouldPriorityPreempt, (Process* newProcess, std::vector<Processor>& processors, unsigned long long currentTime), (const, override));
    MOCK_METHOD(bool, supportsAging, (), (const, override));
    MOCK_METHOD(Process*, getBestCandidate, (unsigned long long currentTime), (const, override));
    MOCK_METHOD(void, removeProcess, (Process* p), (override));
    MOCK_METHOD((std::pair<Process*, unsigned long long>), getNextAgingPreemptionCandidate, (unsigned long long currentTime, Process* running, int agingDelta, unsigned long long agingInterval), (override));
};