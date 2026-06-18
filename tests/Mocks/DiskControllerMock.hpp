#pragma once
#include <gmock/gmock.h>
#include "../../inc/Process.hpp"
#include "../../inc/Event.hpp"
#include <functional>
#include "../../inc/DiskController.hpp"
 

class DiskControllerMock 
{
public:
    MOCK_METHOD(void, requestTransfer_mock, (Process* p, unsigned long long currentTime, std::function<void(Event)> pushEvent));
    MOCK_METHOD(void, onTransferDone_mock, (Process* p, unsigned long long currentTime, std::function<void(Event)> pushEvent));
    MOCK_METHOD(bool, isBusy_mock, (), (const));
    MOCK_METHOD(unsigned long long, getTransferTime_mock, (Process* p), (const));
    MOCK_METHOD(void, ctor_mock, (unsigned int transferRate));
};
