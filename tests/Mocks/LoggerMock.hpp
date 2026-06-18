#pragma once
#include <gmock/gmock.h>
#include "../../inc/Logger.hpp"
#include <string>

class LoggerMock 
{
public:
    MOCK_METHOD(void, logEvent_mock, (unsigned long long time, std::string message));
    MOCK_METHOD(void, exportText_mock, (std::string filename));
    MOCK_METHOD(void, exportJSON_mock, (std::string filename));
    MOCK_METHOD(void, logSnapshot_mock, (Snapshot));
    MOCK_METHOD(void, logProcessorSnapshot_mock, (ProcessorSnapshot));
};
