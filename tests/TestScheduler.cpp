#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <memory>
#include "../inc/Scheduler.hpp"
#include "Mocks/DiskControllerMock.hpp"
#include "Mocks/MemoryManagerMock.hpp"
#include "Mocks/StatisticsMock.hpp"
#include "Mocks/StateManagerMock.hpp"
#include "Mocks/SystemProcessMock.hpp"
#include "Mocks/SchedulingAlgorithmMock.hpp"
#include "Mocks/LoggerMock.hpp"

using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::_;
using ::testing::AnyNumber;

std::unique_ptr<MemoryManagerMock>       g_memoryManagerMock = nullptr;
std::unique_ptr<StatisticsMock>          g_statisticsMock = nullptr;
std::unique_ptr<StateManagerMock>        g_stateManagerMock = nullptr;
std::unique_ptr<SystemProcessMock>       g_systemProcessMock = nullptr;
std::unique_ptr<SchedulingAlgorithmMock> g_schedulingAlgorithmMock = nullptr;
std::unique_ptr<LoggerMock>              g_loggerMock = nullptr;
std::unique_ptr<SchedulingAlgorithmMock> g_algorithmMock = nullptr;

static std::vector<unsigned int> g_exec{10};
static std::vector<unsigned int> g_sys{};

static Process makeProc(unsigned int id, unsigned int priority = 1, unsigned int memory = 256) 
{
    return Process(id, 0, memory, g_exec, g_sys, priority);
}

class SchedulerTest : public ::testing::Test
{
protected:
    std::vector<Processor> processors;
    std::vector<Process>   processes;
    std::unique_ptr<SystemProcess> sysProc;
    std::vector<Event>     pushed;
    unsigned long long     now = 0;

    Statistics stats{1};
    std::unique_ptr<Logger> logger = std::make_unique<Logger>();
    MemoryManager mm{ 768, nullptr };
    std::unique_ptr<Scheduler> sched;

    void buildScheduler(const SimulationParams& params) 
    {
        sched = std::make_unique<Scheduler>(g_algorithmMock.get(), params, logger.get(), mm, stats);
        sched->setEventCallback([this](Event e){ pushed.push_back(e); });
        sched->setProcessorsCallback([this]() -> std::vector<Processor>& { return processors; });
        sched->setSystemProcessCallback([this]() -> SystemProcess& { return *sysProc; });
        sched->setCurrentTimeCallback([this](){ return now; });
        sched->setProcessesCallback([this]() -> std::vector<Process>& { return processes; });
    }

    void SetUp() override 
    {
        g_memoryManagerMock       = std::make_unique<MemoryManagerMock>();
        g_statisticsMock          = std::make_unique<StatisticsMock>();
        g_stateManagerMock        = std::make_unique<StateManagerMock>();
        g_systemProcessMock       = std::make_unique<SystemProcessMock>();
        g_schedulingAlgorithmMock = std::make_unique<SchedulingAlgorithmMock>();
        g_loggerMock              = std::make_unique<LoggerMock>();
        g_algorithmMock           = std::make_unique<SchedulingAlgorithmMock>();

        EXPECT_CALL(*g_memoryManagerMock, ctor_mock(_, _)).Times(AnyNumber());
        EXPECT_CALL(*g_loggerMock, logEvent_mock(_, _)).Times(AnyNumber());
        EXPECT_CALL(*g_systemProcessMock, ctor_mock(_)).Times(AnyNumber());
        // schedule() checks the system process's waiting state on every call that
        // finds a free processor; default to "not waiting" and let SysProc tests override
        EXPECT_CALL(*g_systemProcessMock, get_waiting_mock()).WillRepeatedly(Return(false));
        EXPECT_CALL(*g_systemProcessMock, set_waiting_mock(_)).Times(AnyNumber());

        sysProc = std::make_unique<SystemProcess>(1000);

        SimulationParams params{};
        params.timeSlice = 2;
        params.systemRelease = 1000;
        params.minRunTime = 3;
        params.agingInterval = 5;
        params.agingDelta = 1;
        buildScheduler(params);
    }

    void TearDown() override 
    {
        sched.reset();
        g_memoryManagerMock = nullptr;
        g_statisticsMock = nullptr;
        g_stateManagerMock = nullptr;
        g_systemProcessMock = nullptr;
        g_schedulingAlgorithmMock = nullptr;
        g_loggerMock = nullptr;
        g_algorithmMock = nullptr;
    }
};


TEST_F(SchedulerTest, SCHED_schedule_NoFreeProcessorReturnsFalse) 
{
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors.push_back(p0);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillOnce(Return(false));

    EXPECT_FALSE(sched->schedule());
    EXPECT_TRUE(pushed.empty());
}

TEST_F(SchedulerTest, SCHED_schedule_ReadyQueueEmptyReturnsFalse) 
{
    Processor p0(0);
    p0.set_state(ProcessorState::IDLE);
    processors.push_back(p0);

    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillOnce(Return(true));

    EXPECT_FALSE(sched->schedule());
    EXPECT_TRUE(pushed.empty());
}

TEST_F(SchedulerTest, SCHED_schedule_DispatchesWithQuantumExpire) 
{
    Processor p0(0);
    p0.set_state(ProcessorState::IDLE);
    processors.push_back(p0);
    Process proc = makeProc(1);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillOnce(Return(false));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillOnce(Return(false));
    EXPECT_CALL(*g_algorithmMock, usesQuantum()).WillOnce(Return(true));
    EXPECT_CALL(*g_algorithmMock, getNext(_)).WillOnce(Return(&proc));

    EXPECT_CALL(*g_statisticsMock, recordFirstDispatch_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordContextSwitch_mock()).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordResidentDispatch_mock()).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, onProcessUsed_mock(&proc)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeRunning_mock(&proc, _, 0)).Times(1);

    EXPECT_TRUE(sched->schedule());
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::QUANTUM_EXPIRE);
    EXPECT_EQ(pushed[0].get_time(), 0ull + 2ull); // currentTime + timeSlice
}

TEST_F(SchedulerTest, SCHED_schedule_DispatchesWithIntervalDoneWhenUseQuantumIsFalse) 
{
    Processor p0(0);
    p0.set_state(ProcessorState::IDLE);
    processors.push_back(p0);
    Process proc = makeProc(1);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillOnce(Return(false));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, usesQuantum()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, getNext(_)).WillOnce(Return(&proc));

    EXPECT_CALL(*g_statisticsMock, recordFirstDispatch_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordContextSwitch_mock()).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordResidentDispatch_mock()).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, onProcessUsed_mock(&proc)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeRunning_mock(&proc, _, 0)).Times(1);

    EXPECT_TRUE(sched->schedule());
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::INTERVAL_DONE);
    EXPECT_EQ(pushed[0].get_time(), 0ull + 10ull); // currentTime + remaining
}

TEST_F(SchedulerTest, SCHED_schedule_DispatchesWithIntervalDoneWhenUseQuantumIsTrueButRemainingTimeLesserThanTimeSlice) 
{
    Processor p0(0);
    p0.set_state(ProcessorState::IDLE);
    processors.push_back(p0);
    std::vector<unsigned int> shortExec{1};
    std::vector<unsigned int> noSys{};
    Process proc(1, 0, 256, shortExec, noSys, 1);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillOnce(Return(false));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, usesQuantum()).WillRepeatedly(Return(true)); // Round Robin
    EXPECT_CALL(*g_algorithmMock, getNext(_)).WillOnce(Return(&proc));

    EXPECT_CALL(*g_statisticsMock, recordFirstDispatch_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordContextSwitch_mock()).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordResidentDispatch_mock()).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, onProcessUsed_mock(&proc)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeRunning_mock(&proc, _, 0)).Times(1);

    EXPECT_TRUE(sched->schedule());
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::INTERVAL_DONE);
}

TEST_F(SchedulerTest, SCHED_schedule_AffinityProcessorChosenWhenFree) 
{
    Processor p0(0);
    Processor p1(1);
    p0.set_state(ProcessorState::IDLE);
    p1.set_state(ProcessorState::IDLE);
    processors.push_back(p0);
    processors.push_back(p1);

    Process proc = makeProc(1);
    proc.set_last_processor_id(1); // affinity to processor 1

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillOnce(Return(false));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, usesQuantum()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, getNext(_)).WillOnce(Return(&proc));

    EXPECT_CALL(*g_statisticsMock, recordFirstDispatch_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordContextSwitch_mock()).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordResidentDispatch_mock()).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, onProcessUsed_mock(&proc)).Times(1);

    // makeRunning called with the affinity processor (id 1 -> &processors[1])
    EXPECT_CALL(*g_stateManagerMock, makeRunning_mock(&proc, &processors[1], 0)).Times(1);

    EXPECT_TRUE(sched->schedule());
}

TEST_F(SchedulerTest, SCHED_schedule_SysProcWaitingNoSyscallsOneUserProcessExistsSchedulesNextRelease) 
{
    Processor p0(0);
    p0.set_state(ProcessorState::IDLE);
    Processor p1(1);
    p1.set_state(ProcessorState::RUNNING_USER_PROCESS);
    Process running = makeProc(1);
    running.set_state(ProcessState::RUNNING); // exists, not terminated, not ready
    p1.set_currentProcess(&running);
    processors.push_back(p0);
    processors.push_back(p1);
    processes.push_back(running);
    EXPECT_CALL(*g_systemProcessMock, get_waiting_mock()).WillRepeatedly(Return(true));

    EXPECT_CALL(*g_systemProcessMock, hasPendingSyscalls_mock()).WillOnce(Return(false));
    EXPECT_CALL(*g_algorithmMock, supportsAging()).Times(0);
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(true));

    EXPECT_FALSE(sched->schedule());
    // a SYSPROCESS_RELEASE event was pushed for the next period
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::SYSPROCESS_RELEASE);
    EXPECT_EQ(pushed[0].get_time(), 0ull + 1000ull);  // currentTime + systemRelease
}

TEST_F(SchedulerTest, SCHED_schedule_SysProcWaitingNoSyscallsNoUserProcessExists) 
{
    Processor p0(0);
    p0.set_state(ProcessorState::IDLE);
    processors.push_back(p0);
    EXPECT_CALL(*g_systemProcessMock, get_waiting_mock()).WillRepeatedly(Return(true));

    EXPECT_CALL(*g_systemProcessMock, hasPendingSyscalls_mock()).WillOnce(Return(false));
    EXPECT_CALL(*g_algorithmMock, supportsAging()).Times(0);
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(true));

    EXPECT_FALSE(sched->schedule());
    // No events pushed
    ASSERT_EQ(pushed.size(), 0u);
}

TEST_F(SchedulerTest, SCHED_schedule_SysProcWithSyscallsEmitsSyscallDoneAndAnotherProcessorFree) 
{
    Processor p0(0);
    Processor p1(1);
    p0.set_state(ProcessorState::IDLE);
    p1.set_state(ProcessorState::IDLE);
    processors.push_back(p0);
    processors.push_back(p1);
    EXPECT_CALL(*g_systemProcessMock, get_waiting_mock()).WillRepeatedly(Return(true));

    Process target = makeProc(7);

    EXPECT_CALL(*g_systemProcessMock, hasPendingSyscalls_mock()).WillOnce(Return(true));
    // getNextSysCall: return one syscall (target, 5) then a null terminator
    EXPECT_CALL(*g_systemProcessMock, getNextSysCall_mock())
        .WillOnce(Return(std::make_pair(&target, 5u)))
        .WillRepeatedly(Return(std::make_pair((Process*)nullptr, 0u)));

    EXPECT_CALL(*g_algorithmMock, supportsAging()).Times(0);
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(true));

    sched->schedule();
    // one SYSCALL_DONE event at currentTime + duration (0 + 5)
    EXPECT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_time(), 5ull);
}

TEST_F(SchedulerTest, SCHED_schedule_SysProcWithSyscallsEmitsSyscallDoneAndNoOtherProcessorFree) 
{
    Processor p0(0);
    p0.set_state(ProcessorState::IDLE);
    processors.push_back(p0);
    EXPECT_CALL(*g_systemProcessMock, get_waiting_mock()).WillRepeatedly(Return(true));

    Process target = makeProc(7);

    EXPECT_CALL(*g_systemProcessMock, hasPendingSyscalls_mock()).WillOnce(Return(true));
    // getNextSysCall: return one syscall (target, 5) then a null terminator
    EXPECT_CALL(*g_systemProcessMock, getNextSysCall_mock())
        .WillOnce(Return(std::make_pair(&target, 5u)))
        .WillRepeatedly(Return(std::make_pair((Process*)nullptr, 0u)));

    EXPECT_CALL(*g_algorithmMock, supportsAging()).Times(0);
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(true));

    sched->schedule();
    // one SYSCALL_DONE event at currentTime + duration (0 + 5)
    EXPECT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_time(), 5ull);
}

TEST_F(SchedulerTest, SCHED_schedule_AffinityProcessorBusyFallsBackToAnyFreeProcessor) 
{
    Processor p0(0);
    Processor p1(1);
    p0.set_state(ProcessorState::IDLE); 
    p1.set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors.push_back(p0);
    processors.push_back(p1);

    Process proc = makeProc(1);
    proc.set_last_processor_id(1); // affinity to processor 1 (which is busy)

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, usesQuantum()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, getNext(_)).WillOnce(Return(&proc));

    EXPECT_CALL(*g_statisticsMock, recordFirstDispatch_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordContextSwitch_mock()).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordResidentDispatch_mock()).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, onProcessUsed_mock(&proc)).Times(1);
    // affinity p1 is busy -> find_if returns end() -> falls back to the free processor p0
    EXPECT_CALL(*g_stateManagerMock, makeRunning_mock(&proc, &processors[0], 0)).Times(1);

    EXPECT_TRUE(sched->schedule());
}

TEST_F(SchedulerTest, SCHED_schedule_SetsRemainingTimeFromIntervalWhenZero) 
{
    Processor p0(0);
    p0.set_state(ProcessorState::IDLE);
    processors.push_back(p0);

    Process proc = makeProc(1);
    proc.set_remaining_time(0); // current_interval defaults to 0, cpu_burst[0] = 10

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, usesQuantum()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, getNext(_)).WillOnce(Return(&proc));

    EXPECT_CALL(*g_statisticsMock, recordFirstDispatch_mock(1, 0)).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordContextSwitch_mock()).Times(1);
    EXPECT_CALL(*g_statisticsMock, recordResidentDispatch_mock()).Times(1);
    EXPECT_CALL(*g_memoryManagerMock, onProcessUsed_mock(&proc)).Times(1);
    EXPECT_CALL(*g_stateManagerMock, makeRunning_mock(&proc, _, 0)).Times(1);

    EXPECT_TRUE(sched->schedule());
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::QUANTUM_EXPIRE);
    // remaining was set to the cpu_burst value
    EXPECT_EQ(proc.get_remaining_time(), 10u);
}

// =====================================================================
// scheduleAgingPreemption
// =====================================================================

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_NonAgingReturnsEarly)
{
    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillOnce(Return(false));
    sched->scheduleAgingPreemption();
    EXPECT_TRUE(pushed.empty());
}

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_EmptyReadyQueueReturnsEarly)
{
    // supportsAging passes but the ready queue is empty -> bail before touching processors
    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillOnce(Return(true));
    sched->scheduleAgingPreemption();
    EXPECT_TRUE(pushed.empty());
}

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_NoAgingCandidateFound)
{
    now = 10;
    Processor p0(0);
    Process running = makeProc(2, 2);
    running.set_start_time(0); // eligible (10 >= minRunTime 3)
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    processors.push_back(p0);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    // worst running process exists, but no future aging candidate -> no event
    EXPECT_CALL(*g_algorithmMock, getNextAgingPreemptionCandidate(_, _, _, _)).WillOnce(Return(std::make_pair(nullptr, 0ull)));
    sched->scheduleAgingPreemption();
    EXPECT_TRUE(pushed.empty());
}

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_SchedulesPreemptEventWhenAgingTimeDominates)
{
    now = 10; // currentTime
    Processor p0(0);
    Process running = makeProc(2, 2);
    running.set_start_time(0); // currentTime - startTime = 10 >= minRunTime 3 -> eligible
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    processors.push_back(p0);

    Process waiting = makeProc(1, 8);
    waiting.set_start_waiting_time_in_ready_queue(0);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, getNextAgingPreemptionCandidate(10, &running, _, _)).WillOnce(Return(std::make_pair(&waiting, 37ull)));

    sched->scheduleAgingPreemption();
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::AGING_PREEMPT);
    // preemptTime = max(agingTime 37, cooldownEnd 0+3) = 37
    EXPECT_EQ(pushed[0].get_time(), 37ull);
}

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_PreemptTimeRespectsMinRunTimeCooldown)
{
    now = 10; // currentTime
    Processor p0(0);
    Process running = makeProc(2, 2);
    running.set_start_time(7); // currentTime - startTime = 3 == minRunTime 3 -> just eligible
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    processors.push_back(p0);

    Process waiting = makeProc(1, 8);
    waiting.set_start_waiting_time_in_ready_queue(0);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    // agingTime 5 is sooner than the cooldown end -> cooldown end must win
    EXPECT_CALL(*g_algorithmMock, getNextAgingPreemptionCandidate(10, &running, _, _)).WillOnce(Return(std::make_pair(&waiting, 5ull)));

    sched->scheduleAgingPreemption();
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::AGING_PREEMPT);
    // preemptTime = max(agingTime 5, cooldownEnd 7+3) = 10
    EXPECT_EQ(pushed[0].get_time(), 10ull);
}

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_AllInCooldownSchedulesRetryAtEarliestCooldownEnd)
{
    now = 1; // currentTime
    Processor p0(0);
    Process running = makeProc(2, 2);
    running.set_start_time(0); // currentTime - startTime = 1 < minRunTime 3 -> in cooldown
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    processors.push_back(p0);

    Processor p1(1); // sys processor -> covers the loop's user-check false side
    p1.set_state(ProcessorState::RUNNING_SYS_PROCESS);
    p1.set_currentProcess(nullptr);
    processors.push_back(p1);

    Process waiting = makeProc(1, 8);
    waiting.set_start_waiting_time_in_ready_queue(0);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, getBestCandidate(1)).WillOnce(Return(&waiting));

    sched->scheduleAgingPreemption();
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::AGING_PREEMPT);
    EXPECT_EQ(pushed[0].get_time(), 0ull + 3ull); // cooldownEnd = start_time 0 + minRunTime 3
    EXPECT_TRUE(sched->getHasPendingAgingRetry());
    EXPECT_EQ(sched->getPendingAgingRetryTime(), 3ull);
}

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_AllInCooldownNoMarkerNoEvent)
{
    now = 1;
    Processor p0(0);
    Process running = makeProc(2, 2);
    running.set_start_time(0); // in cooldown
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    processors.push_back(p0);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    // all running processes are in cooldown but there is no waiting candidate to mark -> no event
    EXPECT_CALL(*g_algorithmMock, getBestCandidate(1)).WillOnce(Return(nullptr));

    sched->scheduleAgingPreemption();
    EXPECT_TRUE(pushed.empty());
    EXPECT_FALSE(sched->getHasPendingAgingRetry());
}

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_PendingRetryAlreadyEarlierSkips)
{
    now = 1;
    Processor p0(0);
    Process running = makeProc(2, 2);
    running.set_start_time(0); // in cooldown -> earliestCooldown = 3
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    processors.push_back(p0);

    // a retry is already pending no later than the earliest cooldown -> dedup, do nothing
    sched->setHasPendingAgingRetry(true);
    sched->setPendingAgingRetryTime(3); // 3 <= earliestCooldown 3

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, getBestCandidate(_)).Times(0); // must not even look for a marker

    sched->scheduleAgingPreemption();
    EXPECT_TRUE(pushed.empty());
}

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_PendingRetryLaterStillSchedules)
{
    now = 1;
    Processor p0(0);
    Process running = makeProc(2, 2);
    running.set_start_time(0); // in cooldown -> earliestCooldown = 3
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS);
    p0.set_currentProcess(&running);
    processors.push_back(p0);

    Process waiting = makeProc(1, 8);
    waiting.set_start_waiting_time_in_ready_queue(0);

    // a retry is pending but scheduled later than the earliest cooldown -> reschedule sooner
    sched->setHasPendingAgingRetry(true);
    sched->setPendingAgingRetryTime(10); // 10 <= earliestCooldown 3 is false

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, getBestCandidate(1)).WillOnce(Return(&waiting));

    sched->scheduleAgingPreemption();
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::AGING_PREEMPT);
    EXPECT_EQ(pushed[0].get_time(), 3ull);
    EXPECT_EQ(sched->getPendingAgingRetryTime(), 3ull);
}

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_PicksWorstProcessAmongMultipleRunning)
{
    now = 10;
    Processor p0(0); // running user, priority 5, past cooldown
    Processor p1(1); // running user, priority 9 (worse), past cooldown
    Processor p2(2); // SYS process -> skipped by the user-process check (false side)
    Process r0 = makeProc(1, 5); r0.set_start_time(0);
    Process r1 = makeProc(2, 9); r1.set_start_time(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS); p0.set_currentProcess(&r0);
    p1.set_state(ProcessorState::RUNNING_USER_PROCESS); p1.set_currentProcess(&r1);
    p2.set_state(ProcessorState::RUNNING_SYS_PROCESS);  p2.set_currentProcess(nullptr);
    processors.push_back(p0); processors.push_back(p1); processors.push_back(p2);

    Process waiting = makeProc(3, 12);
    waiting.set_start_waiting_time_in_ready_queue(0);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, getNextAgingPreemptionCandidate(10, &r1, _, _)).WillOnce(Return(std::make_pair(&waiting, 37ull)));

    sched->scheduleAgingPreemption();
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::AGING_PREEMPT);
    // worst is r1 (prio 9). preemptTime = max(37, 0+3) = 37
}

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_TheFirstFoundRunningProcessIsTheWorst)
{
    now = 10;
    Processor p0(0); // priority 9 (worst), found first
    Processor p1(1); // priority 5 (less worse), found second
    Process r0 = makeProc(1, 9); r0.set_start_time(0);
    Process r1 = makeProc(2, 5); r1.set_start_time(0);
    p0.set_state(ProcessorState::RUNNING_USER_PROCESS); p0.set_currentProcess(&r0);
    p1.set_state(ProcessorState::RUNNING_USER_PROCESS); p1.set_currentProcess(&r1);
    processors.push_back(p0); processors.push_back(p1);

    Process waiting = makeProc(3, 12);
    waiting.set_start_waiting_time_in_ready_queue(0);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_algorithmMock, getNextAgingPreemptionCandidate(10, &r0, _, _)).WillOnce(Return(std::make_pair(&waiting, 37ull)));

    sched->scheduleAgingPreemption();
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::AGING_PREEMPT);
}

TEST_F(SchedulerTest, SCHED_scheduleAgingPreemption_NoRunningUserProcessNoAgingEventCreated) 
{
    now = 5;
    Processor p0(0);
    p0.set_state(ProcessorState::RUNNING_SYS_PROCESS); // busy but not a user process
    p0.set_currentProcess(nullptr);
    Processor p1(1);
    p1.set_state(ProcessorState::IDLE); // idle -> also not a worst candidate
    processors.push_back(p0); processors.push_back(p1);

    EXPECT_CALL(*g_algorithmMock, supportsAging()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_algorithmMock, isEmpty()).WillRepeatedly(Return(false));

    sched->scheduleAgingPreemption();
    EXPECT_TRUE(pushed.empty());
}
