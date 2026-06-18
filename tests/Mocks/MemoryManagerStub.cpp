#include "./MemoryManagerMock.hpp"
#include <memory>

extern std::unique_ptr<MemoryManagerMock> g_memoryManagerMock;

MemoryManager::MemoryManager(unsigned int totalRAM, ReplacementPolicy* policy) : totalRAM(totalRAM), usedRAM(0), policy(policy) 
{
    if (g_memoryManagerMock) 
    {
        g_memoryManagerMock->ctor_mock(totalRAM, policy);
    }
}

bool MemoryManager::canFit(Process* p) const { return g_memoryManagerMock->canFit_mock(p); }
void MemoryManager::load(Process* p, unsigned long long t) { g_memoryManagerMock->load_mock(p, t); }
void MemoryManager::reserve(Process* p) { g_memoryManagerMock->reserve_mock(p); }
void MemoryManager::finalizeLoad(Process* p, unsigned long long t) { g_memoryManagerMock->finalizeLoad_mock(p, t); }
void MemoryManager::evict(Process* p) { g_memoryManagerMock->evict_mock(p); }
Process* MemoryManager::getVictim(unsigned long long t) { return g_memoryManagerMock->getVictim_mock(t); }
void MemoryManager::onProcessUsed(Process* p) { g_memoryManagerMock->onProcessUsed_mock(p); }
unsigned int MemoryManager::getAvailableRAM() const { return g_memoryManagerMock->getAvailableRAM_mock(); }
bool MemoryManager::isInRAM(Process* p) const { return g_memoryManagerMock->isInRAM_mock(p); }
bool MemoryManager::hasSuspended() const { return g_memoryManagerMock->hasSuspended_mock(); }
Process* MemoryManager::getSuspended() { return g_memoryManagerMock->getSuspended_mock(); }
void MemoryManager::addSuspended(Process* p) { g_memoryManagerMock->addSuspended_mock(p); }
std::vector<Process*> MemoryManager::getProcessesThatFit() { return g_memoryManagerMock->getProcessesThatFit_mock(); }
void MemoryManager::deleteSuspendedProcess(Process* p) { g_memoryManagerMock->deleteSuspendedProcess_mock(p); }