#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <memory>
#include "../inc/Simulation.hpp"
#include "Mocks/MemoryManagerMock.hpp"
#include "Mocks/DiskControllerMock.hpp"
#include "Mocks/StateManagerMock.hpp"
#include "Mocks/StatisticsMock.hpp"
#include "Mocks/LoggerMock.hpp"
#include "Mocks/SystemProcessMock.hpp"
#include "Mocks/SchedulerMock.hpp"
#include "Mocks/SchedulingAlgorithmMock.hpp"
#include "Mocks/ReplacementPolicyMock.hpp"

using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::_;
using ::testing::AnyNumber;
using ::testing::AtLeast;

std::unique_ptr<MemoryManagerMock>  g_memoryManagerMock = nullptr;
std::unique_ptr<DiskControllerMock> g_diskControllerMock = nullptr;
std::unique_ptr<StateManagerMock>   g_stateManagerMock = nullptr;
std::unique_ptr<StatisticsMock>     g_statisticsMock = nullptr;
std::unique_ptr<LoggerMock>         g_loggerMock = nullptr;
std::unique_ptr<SystemProcessMock>  g_systemProcessMock = nullptr;
std::unique_ptr<SchedulerMock>      g_schedulerMock = nullptr;

static Process makeProc(unsigned int id, unsigned int priority = 1, unsigned int memory = 256, std::vector<unsigned int> exec = {10}, std::vector<unsigned int> sys = {}) 
{
    return Process(id, 0, memory, exec, sys, priority);
}

class SimulationTest : public ::testing::Test 
{
protected:
    std::unique_ptr<SchedulingAlgorithmMock> algoMock;
    std::unique_ptr<MockPolicy>              policyMock;
    std::unique_ptr<Logger>                  logger;
    std::unique_ptr<Statistics>              stats;
    std::unique_ptr<Simulation>              sim;

    SimulationParams params{};

    void wireBackgroundExpectations() 
    {
        EXPECT_CALL(*g_loggerMock, logEvent_mock(_, _)).Times(AnyNumber());
        EXPECT_CALL(*g_memoryManagerMock, ctor_mock(_, _)).Times(AnyNumber());
        EXPECT_CALL(*g_diskControllerMock, ctor_mock(_)).Times(AnyNumber());
        EXPECT_CALL(*g_schedulerMock, setEventCallback_mock(_)).Times(AnyNumber());
        EXPECT_CALL(*g_schedulerMock, setSystemProcessCallback_mock(_)).Times(AnyNumber());
        EXPECT_CALL(*g_schedulerMock, setProcessorsCallback_mock(_)).Times(AnyNumber());
        EXPECT_CALL(*g_schedulerMock, setCurrentTimeCallback_mock(_)).Times(AnyNumber());
        EXPECT_CALL(*g_schedulerMock, setProcessesCallback_mock(_)).Times(AnyNumber());
        EXPECT_CALL(*g_schedulerMock, getHasPendingAgingRetry_mock()).Times(AnyNumber());
        EXPECT_CALL(*g_schedulerMock, setHasPendingAgingRetry_mock(_)).Times(AnyNumber());
        EXPECT_CALL(*g_schedulerMock, getPendingAgingRetryTime_mock()).Times(AnyNumber());
        EXPECT_CALL(*g_schedulerMock, setPendingAgingRetryTime_mock(_)).Times(AnyNumber());
        EXPECT_CALL(*policyMock, getName()).WillRepeatedly(Return("MockPolicy"));
        EXPECT_CALL(*g_systemProcessMock, get_waiting_mock()).WillRepeatedly(Return(false));
        EXPECT_CALL(*g_systemProcessMock, get_period_mock()).WillRepeatedly(Return(1000));
        EXPECT_CALL(*g_systemProcessMock, ctor_mock(_)).Times(AnyNumber());
    }

    void SetUp() override 
    {
        g_memoryManagerMock = std::make_unique<MemoryManagerMock>();
        g_diskControllerMock = std::make_unique<DiskControllerMock>();
        g_stateManagerMock  = std::make_unique<StateManagerMock>();
        g_statisticsMock    = std::make_unique<StatisticsMock>();
        g_loggerMock        = std::make_unique<LoggerMock>();
        g_systemProcessMock = std::make_unique<SystemProcessMock>();
        g_schedulerMock     = std::make_unique<SchedulerMock>();

        algoMock   = std::make_unique<SchedulingAlgorithmMock>();
        policyMock = std::make_unique<MockPolicy>();
        logger     = std::make_unique<Logger>();
        stats      = std::make_unique<Statistics>(1);

        params = SimulationParams{};
        params.noCPUs = 1;
        params.ramSize = 768;
        params.timeSlice = 2;
        params.systemRelease = 1000;
        params.minRunTime = 3;
        params.agingInterval = 5;
        params.agingDelta = 1;
    }

    void TearDown() override
    {
        sim.reset();
        g_memoryManagerMock = nullptr;
        g_diskControllerMock = nullptr;
        g_stateManagerMock = nullptr;
        g_statisticsMock = nullptr;
        g_loggerMock = nullptr;
        g_systemProcessMock = nullptr;
        g_schedulerMock = nullptr;
    }
};

// ---- constructor ----
TEST_F(SimulationTest, SIM_ctor_CreatesIdleProcessors) 
{
    EXPECT_CALL(*g_loggerMock, logEvent_mock(_, _)).Times(AnyNumber());
    EXPECT_CALL(*g_memoryManagerMock, ctor_mock(_, _)).Times(AnyNumber());
    EXPECT_CALL(*g_diskControllerMock, ctor_mock(_)).Times(AnyNumber());

    EXPECT_CALL(*g_schedulerMock, setEventCallback_mock(_))
        .WillOnce(::testing::Invoke([](std::function<void(Event)> cb) {
            Process p(1, 0, 256, {10}, {}, 1);
            cb(Event(EventType::PROCESS_RELEASE, 0, &p, false, 0));
        }));
    EXPECT_CALL(*g_schedulerMock, setSystemProcessCallback_mock(_))
        .WillOnce(::testing::Invoke([](std::function<SystemProcess&()> cb) { cb(); }));
    EXPECT_CALL(*g_schedulerMock, setProcessorsCallback_mock(_))
        .WillOnce(::testing::Invoke([](std::function<std::vector<Processor>&()> cb) { cb(); }));
    EXPECT_CALL(*g_schedulerMock, setCurrentTimeCallback_mock(_))
        .WillOnce(::testing::Invoke([](std::function<unsigned long long()> cb) { cb(); }));
    EXPECT_CALL(*g_schedulerMock, setProcessesCallback_mock(_))
        .WillOnce(::testing::Invoke([](std::function<std::vector<Process>&()> cb) { cb(); }));

    EXPECT_CALL(*policyMock, getName()).WillRepeatedly(Return("MockPolicy"));
    EXPECT_CALL(*g_systemProcessMock, get_waiting_mock()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_systemProcessMock, get_period_mock()).WillRepeatedly(Return(1000));
    EXPECT_CALL(*g_systemProcessMock, ctor_mock(_)).Times(AnyNumber());

    params.noCPUs = 3;
    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    // requires UNIT_TESTING access to `processors`
    ASSERT_EQ(sim->processors.size(), 3u);
    for (auto& p : sim->processors)
        EXPECT_TRUE(p.check_is_idle());
}

// ---- onProcessRelease ----

TEST_F(SimulationTest, SIM_onProcessRelease_ProcessTooBigForRamTerminates)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);

    Process big = makeProc(1, /*priority*/1, /*memory*/1000); // 1000 > ramSize 768 -> cannot ever fit
    Event e(EventType::PROCESS_RELEASE, 0, &big, false, big.get_schedule_version());

    EXPECT_CALL(*g_stateManagerMock, makeTerminated_mock(&big)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordTermination_mock(1, _, _)).Times(1);
    // must bail before the normal release path
    EXPECT_CALL(*g_statisticsMock, recordRelease_mock(_, _)).Times(0);
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(_, _)).Times(0);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(0);

    sim->onProcessRelease(e);
}

TEST_F(SimulationTest, SIM_onProcessRelease_MemoryFitsToPreemptReturnsNullptrLoadsAndSchedules)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    Process proc = makeProc(1);
    Event e(EventType::PROCESS_RELEASE, 0, &proc, false, proc.get_schedule_version());
 
    EXPECT_CALL(*g_statisticsMock, recordRelease_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&proc, _)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, canFit_mock(&proc)).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_memoryManagerMock, load_mock(&proc, _)).Times(1);
    EXPECT_CALL(*algoMock, shouldPriorityPreempt(&proc, _, _)).WillOnce(Return(nullptr));
    EXPECT_CALL(*algoMock, addProcess(&proc)).Times(1);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onProcessRelease(e);
}
 
TEST_F(SimulationTest, SIM_onProcessRelease_EvictsOneVictimThenFitsToPreemptReturnsNullptr) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    Process proc = makeProc(1);
    Process victim = makeProc(2);
    Event e(EventType::PROCESS_RELEASE, 0, &proc, false, proc.get_schedule_version());
 
    EXPECT_CALL(*g_statisticsMock, recordRelease_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&proc, _)).Times(1);
    // first canFit false (enter loop), then true (after eviction), then true (the if)
    EXPECT_CALL(*g_memoryManagerMock, canFit_mock(&proc))
        .WillOnce(Return(false))
        .WillRepeatedly(Return(true));
    EXPECT_CALL(*g_memoryManagerMock, getVictim_mock(_)).WillOnce(Return(&victim));
    EXPECT_CALL(*algoMock, removeProcess(&victim)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, evict_mock(&victim)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeSuspended_mock(&victim)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, addSuspended_mock(&victim)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordPolicyEviction_mock()).Times(1);
 
    EXPECT_CALL(*g_memoryManagerMock, load_mock(&proc, _)).Times(1);
    EXPECT_CALL(*algoMock, shouldPriorityPreempt(&proc, _, _)).WillOnce(Return(nullptr));
    EXPECT_CALL(*algoMock, addProcess(&proc)).Times(1);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onProcessRelease(e);
}
 

TEST_F(SimulationTest, SIM_onProcessRelease_OnSyscallVictimEvictedWithoutSuspending)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);

    Process proc = makeProc(1);
    Process victim = makeProc(2);
    victim.set_state(ProcessState::ON_SYSCALL); // syscall victim is NOT suspended here
    Event e(EventType::PROCESS_RELEASE, 0, &proc, false, proc.get_schedule_version());

    EXPECT_CALL(*g_statisticsMock, recordRelease_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&proc, _)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, canFit_mock(&proc))
        .WillOnce(Return(false))
        .WillRepeatedly(Return(true));
    EXPECT_CALL(*g_memoryManagerMock, getVictim_mock(_)).WillOnce(Return(&victim));
    EXPECT_CALL(*algoMock, removeProcess(&victim)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, evict_mock(&victim)).Times(1);
    // ON_SYSCALL victim -> skip the suspend bookkeeping
    EXPECT_CALL(*g_stateManagerMock, makeSuspended_mock(&victim)).Times(0);
    EXPECT_CALL(*g_memoryManagerMock, addSuspended_mock(&victim)).Times(0);
    EXPECT_CALL(*g_statisticsMock, recordPolicyEviction_mock()).Times(1);

    EXPECT_CALL(*g_memoryManagerMock, load_mock(&proc, _)).Times(1);
    EXPECT_CALL(*algoMock, shouldPriorityPreempt(&proc, _, _)).WillOnce(Return(nullptr));
    EXPECT_CALL(*algoMock, addProcess(&proc)).Times(1);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);

    sim->onProcessRelease(e);
}

TEST_F(SimulationTest, SIM_onProcessRelease_NoVictimSuspendsTheProcess)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    Process proc = makeProc(1);
    Event e(EventType::PROCESS_RELEASE, 0, &proc, false, proc.get_schedule_version());
 
    EXPECT_CALL(*g_statisticsMock, recordRelease_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&proc, _)).Times(1);
    // canFit always false; getVictim null -> break; final if(canFit) false -> suspend
    EXPECT_CALL(*g_memoryManagerMock, canFit_mock(&proc)).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_memoryManagerMock, getVictim_mock(_)).WillOnce(Return(nullptr));
    EXPECT_CALL(*g_stateManagerMock, makeSuspended_mock(&proc)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, addSuspended_mock(&proc)).Times(1);

    EXPECT_CALL(*g_memoryManagerMock, load_mock(_, _)).Times(0);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(0);
 
    sim->onProcessRelease(e);
}
 
TEST_F(SimulationTest, SIM_onProcessRelease_MemoryFitsPreemptsRunningProcess) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    Process proc = makeProc(1, 1);
    Process running = makeProc(2, 9);
    running.set_start_time(0);
 
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    sim->processors.push_back(p0);
 
    Event e(EventType::PROCESS_RELEASE, 5, &proc, false, proc.get_schedule_version());
 
    EXPECT_CALL(*g_statisticsMock, recordRelease_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&proc, _)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, canFit_mock(&proc)).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_memoryManagerMock, load_mock(&proc, _)).Times(1);
    // preempt: return the processor holding running
    EXPECT_CALL(*algoMock, shouldPriorityPreempt(&proc, _, _))
        .WillOnce(Return(&sim->processors[0]));

    EXPECT_CALL(*g_statisticsMock, addBusyTime_mock(_)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, changeOnPreemption_mock(&running, _)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(&sim->processors[0])).Times(1);
    EXPECT_CALL(*algoMock, addProcess(&running)).Times(1); // preempted re-queued in ready
    EXPECT_CALL(*algoMock, addProcess(&proc)).Times(1); // new process queued in ready
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onProcessRelease(e);
}

// ---- OnQuantumExpire ----

TEST_F(SimulationTest, SIM_onQuantumExpire_RequeuesAndSchedules) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    Process proc = makeProc(1);
    proc.set_remaining_time(10);
    proc.set_start_time(0);
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&proc);
    sim->processors.push_back(p0);
 
    Event e(EventType::QUANTUM_EXPIRE, 2, &proc, false, proc.get_schedule_version());
 
    EXPECT_CALL(*g_stateManagerMock, findProcessorFor_mock(&proc, _))
        .WillOnce(Return(&sim->processors[0]));
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(&sim->processors[0])).Times(1);
    EXPECT_CALL(*g_statisticsMock, addBusyTime_mock(_)).Times(1);   // ran = 2 - 0
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&proc, _)).Times(1);
    EXPECT_CALL(*algoMock, addProcess(&proc)).Times(1);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onQuantumExpire(e);
    // remaining reduced by timeSlice (10 - 2 = 8)
    EXPECT_EQ(proc.get_remaining_time(), 8u);
}

// ---- onSysProcessRelease ----

TEST_F(SimulationTest, SIM_onSysProcessRelease_SetsWaitingAndSchedules) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    Event e(EventType::SYSPROCESS_RELEASE, 1000, nullptr, true);

    EXPECT_CALL(*g_systemProcessMock, set_waiting_mock(true)).Times(1);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onSysProcessRelease(e);
}

// ---- onAgingPreempt ----

TEST_F(SimulationTest, SIM_onAgingPreempt_NotAgingAlgorithm) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    Process p = makeProc(1);
    Event e(EventType::AGING_PREEMPT, 10, &p, false, p.get_schedule_version());
 
    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(false));
    sim->onAgingPreempt(e);
    EXPECT_TRUE(sim->eventQueue.empty());
}
 
TEST_F(SimulationTest, SIM_onAgingPreempt_getBestCandidateReturnsNullptr) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    Process p = makeProc(1);
    Event e(EventType::AGING_PREEMPT, 10, &p, false, p.get_schedule_version());
 
    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(true));
    EXPECT_CALL(*algoMock, getBestCandidate(_)).WillOnce(Return(nullptr));
    sim->onAgingPreempt(e);
    EXPECT_TRUE(sim->eventQueue.empty());
}
 
TEST_F(SimulationTest, SIM_onAgingPreempt_AllInCooldownPushesRetryEvent) 
{
    wireBackgroundExpectations();
    
    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 1;
 
    Process waiting = makeProc(1, 8);
    waiting.set_start_waiting_time_in_ready_queue(0);
    Process running = makeProc(2, 2);
    running.set_start_time(0); // at currentTime 1, currentTime-startTime = 1 < minRunTime 3 -> cooldown
 
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    sim->processors.push_back(p0);
 
    Event e(EventType::AGING_PREEMPT, 1, &waiting, false, waiting.get_schedule_version());
 
    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(true));
    EXPECT_CALL(*algoMock, getBestCandidate(_)).WillOnce(Return(&waiting));
 
    sim->onAgingPreempt(e);
    ASSERT_FALSE(sim->eventQueue.empty());
    EXPECT_EQ(sim->eventQueue.top().get_type(), EventType::AGING_PREEMPT);
    EXPECT_EQ(sim->eventQueue.top().get_time(), 3ull); // cooldownEnd 0+3
}

// all-in-cooldown, but a retry no later than the earliest cooldown is already pending -> dedup, no push
TEST_F(SimulationTest, SIM_onAgingPreempt_AllInCooldownPendingRetryAlreadyEarlierSkips)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 1;

    Process waiting = makeProc(1, 8);
    waiting.set_start_waiting_time_in_ready_queue(0);
    Process running = makeProc(2, 2);
    running.set_start_time(0); // cooldown -> earliestCooldown = 3

    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    sim->processors.push_back(p0);

    Event e(EventType::AGING_PREEMPT, 1, &waiting, false, waiting.get_schedule_version());

    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(true));
    EXPECT_CALL(*algoMock, getBestCandidate(_)).WillOnce(Return(&waiting));
    EXPECT_CALL(*g_schedulerMock, getHasPendingAgingRetry_mock()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_schedulerMock, getPendingAgingRetryTime_mock()).WillRepeatedly(Return(3)); // 3 <= earliestCooldown 3
    EXPECT_CALL(*g_schedulerMock, setPendingAgingRetryTime_mock(_)).Times(0); // must not reschedule

    sim->onAgingPreempt(e);
    EXPECT_TRUE(sim->eventQueue.empty()); // deduped, nothing pushed
}

// all-in-cooldown, a retry is pending but scheduled later than the earliest cooldown -> reschedule sooner
TEST_F(SimulationTest, SIM_onAgingPreempt_AllInCooldownPendingRetryLaterStillPushes)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 1;

    Process waiting = makeProc(1, 8);
    waiting.set_start_waiting_time_in_ready_queue(0);
    Process running = makeProc(2, 2);
    running.set_start_time(0); // cooldown -> earliestCooldown = 3

    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    sim->processors.push_back(p0);

    Event e(EventType::AGING_PREEMPT, 1, &waiting, false, waiting.get_schedule_version());

    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(true));
    EXPECT_CALL(*algoMock, getBestCandidate(_)).WillOnce(Return(&waiting));
    EXPECT_CALL(*g_schedulerMock, getHasPendingAgingRetry_mock()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_schedulerMock, getPendingAgingRetryTime_mock()).WillRepeatedly(Return(10)); // 10 <= 3 is false
    EXPECT_CALL(*g_schedulerMock, setPendingAgingRetryTime_mock(3)).Times(1);

    sim->onAgingPreempt(e);
    ASSERT_FALSE(sim->eventQueue.empty());
    EXPECT_EQ(sim->eventQueue.top().get_time(), 3ull);
}

TEST_F(SimulationTest, SIM_onAgingPreempt_DeltaFilterFailsReturns) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    // waiting prio 5, no wait -> effective 5. running prio 5. diff 5-5=0 < delta 1 -> fail
    Process waiting = makeProc(1, 5);
    waiting.set_start_waiting_time_in_ready_queue(10); // at t=10, wait 0
    Process running = makeProc(2, 5);
    running.set_start_time(0); // currentTime - startTime = 10 >= minRunTime 3 -> eligible
 
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    sim->processors.push_back(p0);
    sim->currentTime = 10;
 
    Event e(EventType::AGING_PREEMPT, 10, &waiting, false, waiting.get_schedule_version());
 
    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(true));
    EXPECT_CALL(*algoMock, getBestCandidate(_)).WillOnce(Return(&waiting));
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(0);
 
    sim->onAgingPreempt(e);
}

TEST_F(SimulationTest, SIM_onAgingPreempt_DeltaFilterPassesPreemptsWhenWaitingBetter) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    // waiting base prio 8, waited 100 (= currentTime) -> effective 8 - 100/5 = 8-20 -> becomes 1
    // running prio 5. delta: 5 - 1 = 4 >= 1 ok. effective 1 < 5 = agingDelta -> preempt
    Process waiting = makeProc(1, 8);
    waiting.set_start_waiting_time_in_ready_queue(0);
    Process running = makeProc(2, 5);
    running.set_start_time(0);
 
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    sim->processors.push_back(p0);
    sim->currentTime = 100;
 
    Event e(EventType::AGING_PREEMPT, 100, &waiting, false, waiting.get_schedule_version());
 
    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(true));
    EXPECT_CALL(*algoMock, getBestCandidate(_)).WillOnce(Return(&waiting));
    EXPECT_CALL(*g_statisticsMock, addBusyTime_mock(_)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, changeOnPreemption_mock(&running, _)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(&sim->processors[0])).Times(1);
    EXPECT_CALL(*algoMock, addProcess(&running)).Times(1);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onAgingPreempt(e);
    EXPECT_EQ(waiting.get_last_processor_id(), 0);
}

TEST_F(SimulationTest, SIM_onAgingPreempt_PicksWorstAmongMultipleProcessesSkipsSysProcess) 
{
    wireBackgroundExpectations();
    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 100;
 
    Process waiting = makeProc(1, 8);
    waiting.set_start_waiting_time_in_ready_queue(0); // effective 8-100/5 -> becomes 1
    Process r0 = makeProc(2, 4); r0.set_start_time(0); // past cooldown
    Process r1 = makeProc(3, 9); r1.set_start_time(0); // past cooldown, WORSE
 
    sim->processors.clear();
    Processor p0(0); p0.set_state(ProcessorState::RUNNING_USER_PROCESS); p0.set_currentProcess(&r0);
    Processor p1(1); p1.set_state(ProcessorState::RUNNING_USER_PROCESS); p1.set_currentProcess(&r1);
    Processor p2(2); p2.set_state(ProcessorState::RUNNING_SYS_PROCESS);  p2.set_currentProcess(nullptr);
    sim->processors.push_back(p0); sim->processors.push_back(p1); sim->processors.push_back(p2);
 
    Event e(EventType::AGING_PREEMPT, 100, &waiting, false, waiting.get_schedule_version());
 
    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(true));
    EXPECT_CALL(*algoMock, getBestCandidate(_)).WillOnce(Return(&waiting));
    // worst is r1 (prio 9) on processors[1]; effective waiting 1, delta 9-1=8>=1, 1<9 -> preempt r1
    EXPECT_CALL(*g_statisticsMock, addBusyTime_mock(_)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, changeOnPreemption_mock(&r1, _)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(&sim->processors[1])).Times(1);
    EXPECT_CALL(*algoMock, addProcess(&r1)).Times(1);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onAgingPreempt(e);
    EXPECT_EQ(waiting.get_last_processor_id(), 1); // affinity to the preempted CPU
}
 
TEST_F(SimulationTest, SIM_onAgingPreempt_WorstRunningProcessFoundFirst) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 100;
 
    Process waiting = makeProc(1, 8);
    waiting.set_start_waiting_time_in_ready_queue(0);
    Process r0 = makeProc(2, 9); r0.set_start_time(0); // worst, found first
    Process r1 = makeProc(3, 4); r1.set_start_time(0); // less worse, second
 
    sim->processors.clear();
    Processor p0(0); p0.set_state(ProcessorState::RUNNING_USER_PROCESS); p0.set_currentProcess(&r0);
    Processor p1(1); p1.set_state(ProcessorState::RUNNING_USER_PROCESS); p1.set_currentProcess(&r1);
    sim->processors.push_back(p0); sim->processors.push_back(p1);
 
    Event e(EventType::AGING_PREEMPT, 100, &waiting, false, waiting.get_schedule_version());
 
    EXPECT_CALL(*algoMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*algoMock, getBestCandidate(_)).WillOnce(Return(&waiting));
    // worst stays r0 (prio 9) -> preempt r0 on processors[0]
    EXPECT_CALL(*g_statisticsMock, addBusyTime_mock(_)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, changeOnPreemption_mock(&r0, _)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(&sim->processors[0])).Times(1);
    EXPECT_CALL(*algoMock, addProcess(&r0)).Times(1);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onAgingPreempt(e);
    EXPECT_EQ(waiting.get_last_processor_id(), 0);
}
 
TEST_F(SimulationTest, SIM_onAgingPreempt_NoRunningUserProcessFoundNoRetryEvent) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 5;
 
    Process waiting = makeProc(1, 8);
    waiting.set_start_waiting_time_in_ready_queue(0);
 
    sim->processors.clear();
    Processor p0(0); p0.set_state(ProcessorState::RUNNING_SYS_PROCESS); p0.set_currentProcess(nullptr);
    Processor p1(1); p1.set_state(ProcessorState::IDLE);
    sim->processors.push_back(p0); sim->processors.push_back(p1);
 
    Event e(EventType::AGING_PREEMPT, 5, &waiting, false, waiting.get_schedule_version());
 
    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(true));
    EXPECT_CALL(*algoMock, getBestCandidate(_)).WillOnce(Return(&waiting));
 
    sim->onAgingPreempt(e);
    EXPECT_TRUE(sim->eventQueue.empty()); // no worst, no future cooldown -> nothing pushed
}

TEST_F(SimulationTest, SIM_onAgingPreempt_RetryEventNoPendingReturns)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 5;

    Process waiting = makeProc(1, 8);
    Event e(EventType::AGING_PREEMPT, 5, &waiting, false, UINT_MAX); // retry marker

    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(true));
    EXPECT_CALL(*g_schedulerMock, getHasPendingAgingRetry_mock()).WillRepeatedly(Return(false));
    EXPECT_CALL(*algoMock, getBestCandidate(_)).Times(0); // must not get past the retry guard

    sim->onAgingPreempt(e);
    EXPECT_TRUE(sim->eventQueue.empty());
}

TEST_F(SimulationTest, SIM_onAgingPreempt_RetryEventPendingTimeMismatchReturns)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 5;

    Process waiting = makeProc(1, 8);
    Event e(EventType::AGING_PREEMPT, 5, &waiting, false, UINT_MAX);

    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(true));
    EXPECT_CALL(*g_schedulerMock, getHasPendingAgingRetry_mock()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_schedulerMock, getPendingAgingRetryTime_mock()).WillRepeatedly(Return(99)); // != currentTime 5
    EXPECT_CALL(*algoMock, getBestCandidate(_)).Times(0);

    sim->onAgingPreempt(e);
    EXPECT_TRUE(sim->eventQueue.empty());
}

TEST_F(SimulationTest, SIM_onAgingPreempt_RetryEventMatchingPendingProceeds)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 5;

    Process waiting = makeProc(1, 8);
    Event e(EventType::AGING_PREEMPT, 5, &waiting, false, UINT_MAX);

    EXPECT_CALL(*algoMock, supportsAging()).WillOnce(Return(true));
    EXPECT_CALL(*g_schedulerMock, getHasPendingAgingRetry_mock()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_schedulerMock, getPendingAgingRetryTime_mock()).WillRepeatedly(Return(5)); // == currentTime
    // the retry is consumed
    EXPECT_CALL(*g_schedulerMock, setHasPendingAgingRetry_mock(false)).Times(1);
    EXPECT_CALL(*g_schedulerMock, setPendingAgingRetryTime_mock(_)).Times(AnyNumber());
    // proceeds into the normal flow; no candidate this time -> stops there
    EXPECT_CALL(*algoMock, getBestCandidate(_)).WillOnce(Return(nullptr));

    sim->onAgingPreempt(e);
    EXPECT_TRUE(sim->eventQueue.empty());
}

// ---- onIntervalDone ----

TEST_F(SimulationTest, SIM_onIntervalDone_TerminatesWhenEndsOnBurst)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    // exec has 1 cpu_burst, 0 syscalls -> current_interval 0 == size-1, syscalls(0) < bursts(1)
    Process proc = makeProc(1, 1, 256, {10}, {});
    proc.set_start_time(0);
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&proc);
    sim->processors.push_back(p0);
    sim->currentTime = 10;
 
    Event e(EventType::INTERVAL_DONE, 10, &proc, false, proc.get_schedule_version());
 
    EXPECT_CALL(*g_statisticsMock, addBusyTime_mock(_)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, findProcessorFor_mock(&proc, _))
        .WillOnce(Return(&sim->processors[0]));
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(&sim->processors[0])).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeTerminated_mock(&proc)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, evict_mock(&proc)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordTermination_mock(1, 10, _)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, getProcessesThatFit_mock())
        .WillOnce(Return(std::vector<Process*>{}));
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onIntervalDone(e);
}
 
TEST_F(SimulationTest, SIM_onIntervalDone_SyscallPathNoSuspended) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    // exec 1 cpu_burst, 1 syscall -> syscalls(1) NOT < bursts(1) -> else (syscall) branch
    Process proc = makeProc(1, 1, 256, {10}, {5});
    proc.set_start_time(0);
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&proc);
    sim->processors.push_back(p0);
 
    Event e(EventType::INTERVAL_DONE, 10, &proc, false, proc.get_schedule_version());
 
    EXPECT_CALL(*g_statisticsMock, addBusyTime_mock(_)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, findProcessorFor_mock(&proc, _))
        .WillOnce(Return(&sim->processors[0]));
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(&sim->processors[0])).Times(1);
    // syscall branch
    EXPECT_CALL(*g_stateManagerMock, makeSyscall_mock(&proc)).Times(1);
    EXPECT_CALL(*g_systemProcessMock, addSyscall_mock(&proc, 5)).Times(1);
    // no suspended -> no eager eviction
    EXPECT_CALL(*g_memoryManagerMock, hasSuspended_mock()).WillOnce(Return(false));
    EXPECT_CALL(*g_memoryManagerMock, evict_mock(_)).Times(0);  // NOT evicted
    EXPECT_CALL(*g_memoryManagerMock, getProcessesThatFit_mock())
        .WillOnce(Return(std::vector<Process*>{}));
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onIntervalDone(e);
}
 
TEST_F(SimulationTest, SIM_onIntervalDone_SyscallPathEagerEvictsWhenSuspended) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    Process proc = makeProc(1, 1, 256, {10}, {5});
    proc.set_start_time(0);
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&proc);
    sim->processors.push_back(p0);
 
    Event e(EventType::INTERVAL_DONE, 10, &proc, false, proc.get_schedule_version());
 
    EXPECT_CALL(*g_statisticsMock, addBusyTime_mock(_)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, findProcessorFor_mock(&proc, _))
        .WillOnce(Return(&sim->processors[0]));
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(&sim->processors[0])).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeSyscall_mock(&proc)).Times(1);
    EXPECT_CALL(*g_systemProcessMock, addSyscall_mock(&proc, 5)).Times(1);

    EXPECT_CALL(*g_memoryManagerMock, hasSuspended_mock()).WillOnce(Return(true));
    EXPECT_CALL(*g_memoryManagerMock, evict_mock(&proc)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordEagerEviction_mock()).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, getProcessesThatFit_mock())
        .WillOnce(Return(std::vector<Process*>{}));
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onIntervalDone(e);
}

TEST_F(SimulationTest, SIM_onIntervalDone_SyscallPathEagerEvictionDisabledSkipsEvict)
{
    wireBackgroundExpectations();

    params.eagerEviction = false; // first operand false -> short-circuits, never evicts
    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);

    Process proc = makeProc(1, 1, 256, {10}, {5});
    proc.set_start_time(0);
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&proc);
    sim->processors.push_back(p0);

    Event e(EventType::INTERVAL_DONE, 10, &proc, false, proc.get_schedule_version());

    EXPECT_CALL(*g_statisticsMock, addBusyTime_mock(_)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, findProcessorFor_mock(&proc, _)).WillOnce(Return(&sim->processors[0]));
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(&sim->processors[0])).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeSyscall_mock(&proc)).Times(1);
    EXPECT_CALL(*g_systemProcessMock, addSyscall_mock(&proc, 5)).Times(1);
    // eagerEviction disabled -> second operand never evaluated, no eager eviction
    EXPECT_CALL(*g_memoryManagerMock, hasSuspended_mock()).Times(0);
    EXPECT_CALL(*g_memoryManagerMock, evict_mock(_)).Times(0);
    EXPECT_CALL(*g_statisticsMock, recordEagerEviction_mock()).Times(0);
    EXPECT_CALL(*g_memoryManagerMock, getProcessesThatFit_mock()).WillOnce(Return(std::vector<Process*>{}));
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);

    sim->onIntervalDone(e);
}

TEST_F(SimulationTest, SIM_onIntervalDone_NotLastIntervalGoesToSyscallButSyscallsSizeLesserThanCpuBurstSize)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);

    // 2 bursts, current_interval 0 != size-1 (1) -> first operand false -> else (syscall)
    Process proc = makeProc(1, 1, 256, {10, 10}, {5});
    proc.set_start_time(0);
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&proc);
    sim->processors.push_back(p0);

    Event e(EventType::INTERVAL_DONE, 10, &proc, false, proc.get_schedule_version());

    EXPECT_CALL(*g_statisticsMock, addBusyTime_mock(_)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, findProcessorFor_mock(&proc, _)).WillOnce(Return(&sim->processors[0]));
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(&sim->processors[0])).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeSyscall_mock(&proc)).Times(1);   // syscall path
    EXPECT_CALL(*g_systemProcessMock, addSyscall_mock(&proc, 5)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, hasSuspended_mock()).WillOnce(Return(false));
    EXPECT_CALL(*g_memoryManagerMock, getProcessesThatFit_mock()).WillOnce(Return(std::vector<Process*>{}));
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);

    sim->onIntervalDone(e);
}
 
// ---- onSyscallDone ----

TEST_F(SimulationTest, SIM_onSyscallDone_TerminatesAfterLastSyscall) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    sim->currentTime = 20;
    // 1 cpu_burst, 1 syscall, current_interval 0 == size-1, syscalls(1)==bursts(1) -> terminate
    Process proc = makeProc(1, 1, 256, {10}, {5});
    Event e(EventType::SYSCALL_DONE, 20, &proc, true, proc.get_schedule_version());

    // unconditional batch-counter decrement at the end of onSyscallDone
    EXPECT_CALL(*g_systemProcessMock, get_noCurrentBatchSyscalls_mock()).Times(AnyNumber());
    EXPECT_CALL(*g_systemProcessMock, set_noCurrentBatchSyscalls_mock(_)).Times(AnyNumber());

    EXPECT_CALL(*g_stateManagerMock, makeTerminated_mock(&proc)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, evict_mock(&proc)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordTermination_mock(1, 20, _)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, getProcessesThatFit_mock())
        .WillOnce(Return(std::vector<Process*>{}));

    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onSyscallDone(e);
}
 
TEST_F(SimulationTest, SIM_onSyscallDone_NextIntervalProcessStillInRam) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    // 2 bursts, 1 syscall, current_interval 0 != size-1 (1) -> else branch (advance interval)
    Process proc = makeProc(1, 1, 256, {10, 10}, {5});
    Event e(EventType::SYSCALL_DONE, 20, &proc, true, proc.get_schedule_version());
 
    EXPECT_CALL(*g_memoryManagerMock, isInRAM_mock(&proc)).WillOnce(Return(true));
    EXPECT_CALL(*g_memoryManagerMock, getAvailableRAM_mock()).Times(AnyNumber());
    // unconditional batch-counter decrement at the end of onSyscallDone
    EXPECT_CALL(*g_systemProcessMock, get_noCurrentBatchSyscalls_mock()).Times(AnyNumber());
    EXPECT_CALL(*g_systemProcessMock, set_noCurrentBatchSyscalls_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&proc, _)).Times(1);
    EXPECT_CALL(*algoMock, addProcess(&proc)).Times(1);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);

    sim->onSyscallDone(e);
    EXPECT_EQ(proc.get_current_interval(), 1);
}
 
TEST_F(SimulationTest, SIM_onSyscallDone_NextIntervalProcessEvictedStaysSuspended) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    Process proc = makeProc(1, 1, 256, {10, 10}, {5});
    Event e(EventType::SYSCALL_DONE, 20, &proc, true, proc.get_schedule_version());
 
    EXPECT_CALL(*g_memoryManagerMock, isInRAM_mock(&proc)).WillOnce(Return(false));
    EXPECT_CALL(*g_memoryManagerMock, getAvailableRAM_mock()).Times(AnyNumber());
    // unconditional batch-counter decrement at the end of onSyscallDone
    EXPECT_CALL(*g_systemProcessMock, get_noCurrentBatchSyscalls_mock()).Times(AnyNumber());
    EXPECT_CALL(*g_systemProcessMock, set_noCurrentBatchSyscalls_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*g_stateManagerMock, makeSuspended_mock(&proc)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, addSuspended_mock(&proc)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, getProcessesThatFit_mock())
        .WillOnce(Return(std::vector<Process*>{}));
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onSyscallDone(e);
}

TEST_F(SimulationTest, SIM_onSyscallDone_BatchCounterZeroFreesSysProcAndSchedulesRelease) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 20;
 
    // next-interval path (not terminate): 2 bursts, 1 syscall, in RAM
    Process proc = makeProc(1, 1, 256, {10, 10}, {5});
    Event e(EventType::SYSCALL_DONE, 20, &proc, true, proc.get_schedule_version());
 
    // a processor running the SYS process, to be freed when batch hits 0
    sim->processors.clear();
    Processor sysP(0);
    sysP.set_state(ProcessorState::RUNNING_SYS_PROCESS);
    sysP.set_currentProcess(nullptr);
    sim->processors.push_back(sysP);
 
    EXPECT_CALL(*g_memoryManagerMock, isInRAM_mock(&proc)).WillOnce(Return(true));
    EXPECT_CALL(*g_memoryManagerMock, getAvailableRAM_mock()).Times(AnyNumber());
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&proc, _)).Times(1);
    EXPECT_CALL(*algoMock, addProcess(&proc)).Times(1);

    // batch counter: code reads it after decrement.
    EXPECT_CALL(*g_systemProcessMock, get_noCurrentBatchSyscalls_mock())
        .WillOnce(Return(1))     // for the decrement expression
        .WillRepeatedly(Return(0)); // for the == 0 check
    EXPECT_CALL(*g_systemProcessMock, set_noCurrentBatchSyscalls_mock(0)).Times(1);
 
    // batch == 0 -> free the RUNNING_SYS_PROCESS processor
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(&sim->processors[0])).Times(1);
    // and a SYSPROCESS_RELEASE is pushed (into the real eventQueue)
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onSyscallDone(e);
 
    // verify the next-release event landed in the queue
    ASSERT_FALSE(sim->eventQueue.empty());
    EXPECT_EQ(sim->eventQueue.top().get_type(), EventType::SYSPROCESS_RELEASE);
    EXPECT_EQ(sim->eventQueue.top().get_time(), 20ull + 1000ull);
}

TEST_F(SimulationTest, SIM_onSyscallDone_LastIntervalNotTerminateAndBatchSizeofSyscallsNotZero) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    // 2 bursts, 1 syscall; current_interval = 1 (last) -> first operand true,
    // syscalls(1) == bursts(2) -> false -> NOT terminate -> else
    Process proc = makeProc(1, 1, 256, {10, 10}, {5});
    proc.set_current_interval(1);
    Event e(EventType::SYSCALL_DONE, 20, &proc, true, proc.get_schedule_version());
 
    EXPECT_CALL(*g_memoryManagerMock, isInRAM_mock(&proc)).WillOnce(Return(true));
    EXPECT_CALL(*g_memoryManagerMock, getAvailableRAM_mock()).Times(AnyNumber());
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&proc, _)).Times(1);
    EXPECT_CALL(*algoMock, addProcess(&proc)).Times(1);
 
    // batch counter: 3 -> decrement -> 2 (nonzero)
    EXPECT_CALL(*g_systemProcessMock, get_noCurrentBatchSyscalls_mock())
        .WillOnce(Return(3))        // decrement expression
        .WillRepeatedly(Return(2)); // == 0 check (nonzero)
    EXPECT_CALL(*g_systemProcessMock, set_noCurrentBatchSyscalls_mock(2)).Times(1);
 
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onSyscallDone(e);
 
    EXPECT_EQ(proc.get_current_interval(), 2);
    EXPECT_TRUE(sim->eventQueue.empty());
}

// ---- onDiskLoadDone ----

TEST_F(SimulationTest, SIM_onDiskLoadDone_FinalizesAndSchedules) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
 
    Process proc = makeProc(1);
    Event e(EventType::LOAD_FROM_DISK_DONE, 5, &proc, false, proc.get_schedule_version());
 
    EXPECT_CALL(*g_memoryManagerMock, finalizeLoad_mock(&proc, _)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, deleteSuspendedProcess_mock(&proc)).Times(AnyNumber());
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&proc, _)).Times(1);
    EXPECT_CALL(*g_diskControllerMock, onTransferDone_mock(&proc, _, _))
        .WillOnce(::testing::Invoke([](Process* p, unsigned long long t,
                            std::function<void(Event)> cb) {
            Event next(EventType::LOAD_FROM_DISK_DONE, t + 2, p, false,
                       p->get_schedule_version());
            cb(next);   // invokes the handler's lambda -> eventQueue.push(next)
        }));
    EXPECT_CALL(*g_memoryManagerMock, getProcessesThatFit_mock())
        .WillOnce(Return(std::vector<Process*>{}));
    EXPECT_CALL(*algoMock, addProcess(&proc)).Times(1);
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(1);
 
    sim->onDiskLoadDone(e);
}

// ---- loadSuspendedProcesses ----

TEST_F(SimulationTest, SIM_loadSuspendedProcesses_NoneFitDoesNothing) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);

    EXPECT_CALL(*g_memoryManagerMock, getProcessesThatFit_mock())
        .WillOnce(Return(std::vector<Process*>{}));

    EXPECT_CALL(*g_memoryManagerMock, reserve_mock(_)).Times(0);
    EXPECT_CALL(*g_diskControllerMock, requestTransfer_mock(_, _, _)).Times(0);

    sim->loadSuspendedProcesses();
}
 
TEST_F(SimulationTest, SIM_loadSuspendedProcesses_LoadsFittingProcess) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);

    static Process p = makeProc(1);
    EXPECT_CALL(*g_memoryManagerMock, getProcessesThatFit_mock())
        .WillOnce(Return(std::vector<Process*>{&p}));
        
    EXPECT_CALL(*g_memoryManagerMock, reserve_mock(&p)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordSwapIn_mock()).Times(1);
    EXPECT_CALL(*g_diskControllerMock, requestTransfer_mock(&p, _, _)).
        WillOnce(::testing::Invoke([](Process* p, unsigned long long t,
                            std::function<void(Event)> cb) {
            Event next(EventType::LOAD_FROM_DISK_DONE, t + 2, p, false,
                       p->get_schedule_version());
            cb(next);   // invokes the handler's lambda -> eventQueue.push(next)
        }));
    sim->loadSuspendedProcesses();
    EXPECT_EQ(p.get_state(), ProcessState::LOADING);
}
 
// ---- initEvents ----

TEST_F(SimulationTest, SIM_initEvents_PushesReleaseEventsAndSysRelease) 
{
    wireBackgroundExpectations();

    std::vector<Process> procs{ makeProc(1), makeProc(2) };

    sim = std::make_unique<Simulation>(params, procs, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->initEvents();

    // 2 process releases + 1 sys release = 3 events
    EXPECT_EQ(sim->eventQueue.size(), 3u);
}
 

TEST_F(SimulationTest, SIM_initEvents_OnlySysReleaseWhenNoProcesses) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->initEvents();

    ASSERT_EQ(sim->eventQueue.size(), 1u);
    EXPECT_EQ(sim->eventQueue.top().get_type(), EventType::SYSPROCESS_RELEASE);
}
 
// ---- handleEvent ----

TEST_F(SimulationTest, SIM_handleEvent_DispatchesAllTypes) 
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);

    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(AnyNumber());
    EXPECT_CALL(*g_systemProcessMock, set_waiting_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*g_systemProcessMock, get_noCurrentBatchSyscalls_mock()).WillRepeatedly(Return(5));
    EXPECT_CALL(*g_systemProcessMock, set_noCurrentBatchSyscalls_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*g_systemProcessMock, addSyscall_mock(_, _)).Times(AnyNumber());
    EXPECT_CALL(*g_statisticsMock, recordRelease_mock(_, _)).Times(AnyNumber());
    EXPECT_CALL(*g_statisticsMock, addBusyTime_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*g_statisticsMock, recordTermination_mock(_, _, _)).Times(AnyNumber());
    EXPECT_CALL(*g_memoryManagerMock, canFit_mock(_)).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_memoryManagerMock, load_mock(_, _)).Times(AnyNumber());
    EXPECT_CALL(*g_memoryManagerMock, evict_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*g_memoryManagerMock, isInRAM_mock(_)).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_memoryManagerMock, hasSuspended_mock()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_memoryManagerMock, getProcessesThatFit_mock()).WillRepeatedly(Return(std::vector<Process*>{}));
    EXPECT_CALL(*g_memoryManagerMock, finalizeLoad_mock(_, _)).Times(AnyNumber());
    EXPECT_CALL(*g_memoryManagerMock, getAvailableRAM_mock()).Times(AnyNumber());
    EXPECT_CALL(*g_memoryManagerMock, deleteSuspendedProcess_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*g_diskControllerMock, onTransferDone_mock(_, _, _)).Times(AnyNumber());
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(_, _)).Times(AnyNumber());
    EXPECT_CALL(*g_stateManagerMock, makeTerminated_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*g_stateManagerMock, makeSyscall_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*g_stateManagerMock, findProcessorFor_mock(_, _)).WillRepeatedly(Return(nullptr));
    EXPECT_CALL(*g_stateManagerMock, freeProcessor_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*algoMock, addProcess(_)).Times(AnyNumber());
    EXPECT_CALL(*algoMock, shouldPriorityPreempt(_, _, _)).WillRepeatedly(Return(nullptr));
    EXPECT_CALL(*algoMock, supportsAging()).WillRepeatedly(Return(false));  // onAgingPreempt early-returns

    Process p = makeProc(1, 1, 256, {10}, {});
    p.set_start_time(0);

    Event e1(EventType::PROCESS_RELEASE,    0, &p, false, p.get_schedule_version());
    Event e2(EventType::QUANTUM_EXPIRE,     0, &p, false, p.get_schedule_version());
    Event e3(EventType::INTERVAL_DONE,      0, &p, false, p.get_schedule_version());
    Event e4(EventType::SYSCALL_DONE,       0, &p, true,  p.get_schedule_version());
    Event e5(EventType::LOAD_FROM_DISK_DONE,0, &p, false, p.get_schedule_version());
    Event e6(EventType::SYSPROCESS_RELEASE, 0, nullptr, true);
    Event e7(EventType::AGING_PREEMPT,      0, &p, false, p.get_schedule_version());

    sim->handleEvent(e1);
    sim->handleEvent(e2);
    sim->handleEvent(e3);
    sim->handleEvent(e4);
    sim->handleEvent(e5);
    sim->handleEvent(e6);
    sim->handleEvent(e7);
    // reaching here without crashing = all seven cases dispatched
    SUCCEED();
}
 
// ---- run ----

TEST_F(SimulationTest, SIM_run_ProcessesEventsUntilEmptyAndSetsEndTime) 
{
    wireBackgroundExpectations();

    Process p = makeProc(1);

    sim = std::make_unique<Simulation>(params, std::vector<Process>{p}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);

    Process& internalProc = sim->processes[0];

    EXPECT_CALL(*g_statisticsMock, recordRelease_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&internalProc, _)).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, canFit_mock(&internalProc)).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_memoryManagerMock, load_mock(&internalProc, _)).Times(1);
    EXPECT_CALL(*algoMock, shouldPriorityPreempt(&internalProc, _, _)).WillOnce(Return(nullptr));
    EXPECT_CALL(*algoMock, addProcess(&internalProc)).Times(1);
    EXPECT_CALL(*g_loggerMock, logSnapshot_mock(_)).Times(2);
    EXPECT_CALL(*g_loggerMock, logProcessorSnapshot_mock(_)).Times(2);


    EXPECT_CALL(*g_systemProcessMock, set_waiting_mock(true)).Times(AnyNumber());
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(AnyNumber());
    EXPECT_CALL(*g_statisticsMock, setEndTime_mock(_)).Times(1);

    sim->run(); 
    EXPECT_TRUE(sim->eventQueue.empty());
}

TEST_F(SimulationTest, SIM_run_SkipsStaleEvent)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);


    Process stale = makeProc(1);
    stale.set_schedule_version(5);
    sim->eventQueue.push(Event(EventType::PROCESS_RELEASE, 0, &stale, false, 0));

    EXPECT_CALL(*g_systemProcessMock, set_waiting_mock(true)).Times(AnyNumber());
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(AnyNumber());
    EXPECT_CALL(*g_statisticsMock, setEndTime_mock(_)).Times(1);
    EXPECT_CALL(*g_loggerMock, logProcessorSnapshot_mock(_)).Times(AnyNumber());
    // the stale event must be skipped, never handled
    EXPECT_CALL(*g_statisticsMock, recordRelease_mock(_, _)).Times(0);
    EXPECT_CALL(*g_stateManagerMock, makeReady_mock(&stale, _)).Times(0);

    sim->run();
    EXPECT_TRUE(sim->eventQueue.empty());
}

TEST_F(SimulationTest, SIM_run_RetryVersionNotStaleAndSkipsSnapshotWhenNextEventSameTime)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);

    Process waiting = makeProc(1, 8);
    // two retry-marker aging events sharing time 5; supportsAging() false -> each is a no-op
    sim->eventQueue.push(Event(EventType::AGING_PREEMPT, 5, &waiting, false, UINT_MAX));
    sim->eventQueue.push(Event(EventType::AGING_PREEMPT, 5, &waiting, false, UINT_MAX));

    EXPECT_CALL(*algoMock, supportsAging()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_schedulerMock, schedule_mock()).Times(AnyNumber());
    EXPECT_CALL(*g_systemProcessMock, set_waiting_mock(true)).Times(AnyNumber());
    EXPECT_CALL(*g_loggerMock, logSnapshot_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*g_loggerMock, logProcessorSnapshot_mock(_)).Times(AnyNumber());
    EXPECT_CALL(*g_statisticsMock, setEndTime_mock(_)).Times(1);

    sim->run();
    // first retry event was handled (not skipped as stale) -> currentTime advanced to 5
    EXPECT_EQ(sim->currentTime, 5ull);
}

// ---- snapshotAll ----

TEST_F(SimulationTest, SIM_snapshotAll_RunningProcessState)
{
    wireBackgroundExpectations();

    Process p = makeProc(1);
    p.set_state(ProcessState::RUNNING);

    sim = std::make_unique<Simulation>(params, std::vector<Process>{p}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);

    EXPECT_CALL(*g_loggerMock, logSnapshot_mock(_)).Times(1);
    
    sim->snapshotAll();
}

TEST_F(SimulationTest, SIM_snapshotAll_NoRunningProcessState)
{
    wireBackgroundExpectations();

    Process p = makeProc(1);
    p.set_state(ProcessState::ON_SYSCALL);

    sim = std::make_unique<Simulation>(params, std::vector<Process>{p}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);


    EXPECT_CALL(*g_loggerMock, logSnapshot_mock(_)).Times(1);
    
    sim->snapshotAll();
}

// ---- snapshotProcessors ----

TEST_F(SimulationTest, SIM_snapshotProcessors_RunningUserProcessWithCurrentProcess)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 42;

    Process running = makeProc(7);
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    sim->processors.push_back(p0);

    ProcessorSnapshot captured{};
    EXPECT_CALL(*g_loggerMock, logProcessorSnapshot_mock(_))
        .WillOnce(::testing::Invoke([&captured](const ProcessorSnapshot& s) {
            captured = s;
        }));

    sim->snapshotProcessors();

    EXPECT_EQ(captured.state, "USER");
    EXPECT_EQ(captured.processId, 7);
    EXPECT_EQ(captured.processorId, 0);
    EXPECT_EQ(captured.time, 42ull);
}

TEST_F(SimulationTest, SIM_snapshotProcessors_RunningUserProcessWithNullCurrentProcess)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 13;

    // RUNNING_USER_PROCESS but currentProcess == nullptr -> the inner if is false, pid stays -1
    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(nullptr);
    sim->processors.push_back(p0);

    ProcessorSnapshot captured{};
    EXPECT_CALL(*g_loggerMock, logProcessorSnapshot_mock(_))
        .WillOnce(::testing::Invoke([&captured](const ProcessorSnapshot& s) {
            captured = s;
        }));

    sim->snapshotProcessors();

    EXPECT_EQ(captured.state, "USER");
    EXPECT_EQ(captured.processId, -1);
    EXPECT_EQ(captured.processorId, 0);
    EXPECT_EQ(captured.time, 13ull);
}

TEST_F(SimulationTest, SIM_snapshotProcessors_RunningSysProcess)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 8;

    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_SYS_PROCESS);
    p0.set_currentProcess(nullptr);
    sim->processors.push_back(p0);

    ProcessorSnapshot captured{};
    EXPECT_CALL(*g_loggerMock, logProcessorSnapshot_mock(_))
        .WillOnce(::testing::Invoke([&captured](const ProcessorSnapshot& s) {
            captured = s;
        }));

    sim->snapshotProcessors();

    EXPECT_EQ(captured.state, "SYS");
    EXPECT_EQ(captured.processId, -1);
    EXPECT_EQ(captured.processorId, 0);
    EXPECT_EQ(captured.time, 8ull);
}

TEST_F(SimulationTest, SIM_snapshotProcessors_IdleProcessorDefaultBranch)
{
    wireBackgroundExpectations();

    sim = std::make_unique<Simulation>(params, std::vector<Process>{}, algoMock.get(),
                                       logger.get(), policyMock.get(), *stats);
    sim->currentTime = 99;

    sim->processors.clear();
    Processor p0(0);
    p0.set_state(ProcessorState::IDLE);
    sim->processors.push_back(p0);

    ProcessorSnapshot captured{};
    EXPECT_CALL(*g_loggerMock, logProcessorSnapshot_mock(_))
        .WillOnce(::testing::Invoke([&captured](const ProcessorSnapshot& s) {
            captured = s;
        }));

    sim->snapshotProcessors();

    EXPECT_EQ(captured.state, "IDLE");
    EXPECT_EQ(captured.processId, -1);
    EXPECT_EQ(captured.processorId, 0);
    EXPECT_EQ(captured.time, 99ull);
}