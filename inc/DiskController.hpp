#pragma once

#include "Process.hpp"
#include "Event.hpp"
#include <queue>
#include <functional>

class DiskController 
{
public:
    DiskController(unsigned int transferRate);

    void requestTransfer(Process* p, unsigned long long currentTime,
                         std::function<void(Event)> pushEvent);
    void onTransferDone(Process* p, unsigned long long currentTime,
                        std::function<void(Event)> pushEvent);
    bool isBusy() const;
    unsigned long long getTransferTime(Process* p) const;

private:
    unsigned int transferRate;
    bool busy;
    std::queue<Process*> ioQueue;

    void startNextTransfer(unsigned long long currentTime,
                           std::function<void(Event)> pushEvent);
};