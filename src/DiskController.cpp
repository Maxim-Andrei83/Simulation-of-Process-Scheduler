#include "../inc/DiskController.hpp"

DiskController::DiskController(unsigned int transferRate) : transferRate(transferRate), busy(false) {}

unsigned long long DiskController::getTransferTime(Process* p) const
{
    return ((unsigned long long)p->get_ram_memory() + transferRate - 1) / transferRate;
}

void DiskController::requestTransfer(Process* p, unsigned long long currentTime, std::function<void(Event)> pushEvent)
{
    if(busy) 
    {
        ioQueue.push(p);
    } 
    else 
    {
        busy = true;
        unsigned long long transferTime = getTransferTime(p);

        Event e(EventType::LOAD_FROM_DISK_DONE, currentTime + transferTime, p, false, p->get_schedule_version());
        pushEvent(e);
    }
}

void DiskController::onTransferDone(Process* p, unsigned long long currentTime, std::function<void(Event)> pushEvent)
{
    busy = false;
    startNextTransfer(currentTime, pushEvent);
}

void DiskController::startNextTransfer(unsigned long long currentTime, std::function<void(Event)> pushEvent)
{
    if(!ioQueue.empty()) 
    {
        Process* next = ioQueue.front();
        ioQueue.pop();
        busy = true;
        unsigned long long transferTime = getTransferTime(next);

        Event e(EventType::LOAD_FROM_DISK_DONE, currentTime + transferTime, next, false, next->get_schedule_version());
        pushEvent(e);
    }
}

bool DiskController::isBusy() const
{
    return busy;
}