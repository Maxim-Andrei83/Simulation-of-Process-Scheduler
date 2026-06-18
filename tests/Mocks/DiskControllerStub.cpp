#include "./DiskControllerMock.hpp"
#include <memory>

extern std::unique_ptr<DiskControllerMock> g_diskControllerMock;

DiskController::DiskController(unsigned int transferRate) : transferRate(transferRate), busy(false) 
{
    if (g_diskControllerMock) 
    {
        g_diskControllerMock->ctor_mock(transferRate);
    }
}

void DiskController::requestTransfer(Process* p, unsigned long long currentTime, std::function<void(Event)> pushEvent) 
{
    g_diskControllerMock->requestTransfer_mock(p, currentTime, pushEvent);
}

void DiskController::onTransferDone(Process* p, unsigned long long currentTime, std::function<void(Event)> pushEvent) 
{
    g_diskControllerMock->onTransferDone_mock(p, currentTime, pushEvent);
}

bool DiskController::isBusy() const
{
    return g_diskControllerMock->isBusy_mock();
}

unsigned long long DiskController::getTransferTime(Process* p) const 
{
    return g_diskControllerMock->getTransferTime_mock(p);
}

void DiskController::startNextTransfer(unsigned long long currentTime, std::function<void(Event)> pushEvent)                          
{
    (void)currentTime; (void)pushEvent;
}