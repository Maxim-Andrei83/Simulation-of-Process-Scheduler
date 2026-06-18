#pragma once
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "../../inc/ReplacementPolicy.hpp"

using ::testing::Return;
using ::testing::_;

class MockPolicy : public ReplacementPolicy 
{
public:
    MOCK_METHOD(void, onProcessInserted, (Process* p), (override));
    MOCK_METHOD(void, onProcessEvicted,  (Process* p), (override));
    MOCK_METHOD(void, onProcessUsed,     (Process* p), (override));
    MOCK_METHOD(Process*, getVictim, (unsigned long long currentTime), (override));
    MOCK_METHOD(std::string, getName, (), (const, override));
};