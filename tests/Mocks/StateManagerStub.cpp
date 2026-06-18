#include "./StateManagerMock.hpp"
#include <memory>

extern std::unique_ptr<StateManagerMock> g_stateManagerMock;

void StateManager::makeReady(Process* p, unsigned long long t) { g_stateManagerMock->makeReady_mock(p, t); }
void StateManager::makeRunning(Process* p, Processor* proc, unsigned long long t) { g_stateManagerMock->makeRunning_mock(p, proc, t); }
void StateManager::makeTerminated(Process* p) { g_stateManagerMock->makeTerminated_mock(p); }
void StateManager::makeSyscall(Process* p) { g_stateManagerMock->makeSyscall_mock(p); }
void StateManager::changeOnPreemption(Process* p, unsigned long long t) { g_stateManagerMock->changeOnPreemption_mock(p, t); }
void StateManager::makeSuspended(Process* process) { g_stateManagerMock->makeSuspended_mock(process); }
void StateManager::freeProcessor(Processor* proc) { g_stateManagerMock->freeProcessor_mock(proc); }
Processor* StateManager::findProcessorFor(Process* p, std::vector<Processor>& processors) { return g_stateManagerMock->findProcessorFor_mock(p, processors); }