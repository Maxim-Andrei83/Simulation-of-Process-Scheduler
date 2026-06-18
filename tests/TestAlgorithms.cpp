#include <gtest/gtest.h>
#include <climits>
#include "../inc/Process.hpp"
#include "../inc/RoundRobinAlgorithm.hpp"
#include "../inc/FCFSAlgorithm.hpp"
#include "../inc/SRTFAlgorithm.hpp"
#include "../inc/PreemptivePriorityAlgorithm.hpp"
#include "../inc/PreemptivePriorityAgingAlgorithm.hpp"

static Process makeProc(unsigned int id, unsigned int priority = 1, unsigned int memory = 256) 
{
    std::vector<unsigned int> exec{10};
    std::vector<unsigned int> sys{};
    Process p(id, /*release*/0, memory, exec, sys, priority);
    p.set_state(ProcessState::READY);
    return p;
}

class RoundRobinTest : public ::testing::Test 
{
protected:
    RoundRobinAlgorithm rr;
    Process p1 = makeProc(1);
    Process p2 = makeProc(2);
    Process p3 = makeProc(3);

    RoundRobinTest() {}

    void SetUp() override 
    {
        EXPECT_EQ(rr.getName(), "Round Robin");
    }
};

TEST_F(RoundRobinTest, RR_isEmpty_IsEmptyInitially) 
{
    EXPECT_TRUE(rr.isEmpty());
}

TEST_F(RoundRobinTest, RR_getNext_GetNextReturnsNullWhenEmpty) 
{
    EXPECT_EQ(rr.getNext(0), nullptr);
}

TEST_F(RoundRobinTest, RR_getNext_addProcess_GetBestCandidateDoesNotRemove) 
{
    rr.addProcess(&p1);
    rr.addProcess(&p2);
    EXPECT_EQ(rr.getBestCandidate(0)->get_process_id(), 1u);
    EXPECT_EQ(rr.getBestCandidate(0)->get_process_id(), 1u);  // still there
    EXPECT_FALSE(rr.isEmpty());
}

TEST_F(RoundRobinTest, RR_removeProcess_RemoveProcess) 
{
    rr.addProcess(&p1);
    rr.addProcess(&p2);
    rr.removeProcess(&p1);
    EXPECT_EQ(rr.getNext(0)->get_process_id(), 2u);   // p1 gone, p2 next
}

TEST_F(RoundRobinTest, RR_Properties) 
{
    EXPECT_TRUE(rr.usesQuantum());
    EXPECT_FALSE(rr.supportsAging());
    std::vector<Processor> procs;
    EXPECT_EQ(rr.shouldPriorityPreempt(&p1, procs, 0), nullptr);
    
    auto agingCandidate = rr.getNextAgingPreemptionCandidate(2, nullptr, 2, 2);
    EXPECT_EQ(agingCandidate.first, nullptr);
    EXPECT_EQ(agingCandidate.second, ULLONG_MAX);
}

// =========== FCFSAlgorithm tests ===========

class FCFSTest : public ::testing::Test 
{
protected:
    FCFSAlgorithm fcfs;
    Process p1 = makeProc(1);
    Process p2 = makeProc(2);
    Process p3 = makeProc(3);

    FCFSTest() {}

    void SetUp() override 
    {
        EXPECT_EQ(fcfs.getName(), "First-Come-First-Serve");
    }
};

TEST_F(FCFSTest, FCFS_getNext_FifoOrder) 
{
    fcfs.addProcess(&p1);
    fcfs.addProcess(&p2);
    fcfs.addProcess(&p3);
    EXPECT_EQ(fcfs.getNext(0)->get_process_id(), 1u);
    EXPECT_EQ(fcfs.getNext(0)->get_process_id(), 2u);
    EXPECT_EQ(fcfs.getNext(0)->get_process_id(), 3u);
    EXPECT_TRUE(fcfs.isEmpty());
}

TEST_F(FCFSTest, FCFS_getNext_GetNextReturnsNullWhenEmpty) 
{
    EXPECT_EQ(fcfs.getNext(0), nullptr);
}

TEST_F(FCFSTest, FCFS_getBestCandidate_GetBestCandidateDoesNotRemove) 
{
    fcfs.addProcess(&p1);
    fcfs.addProcess(&p2);
    EXPECT_EQ(fcfs.getBestCandidate(0)->get_process_id(), 1u);
    EXPECT_EQ(fcfs.getBestCandidate(0)->get_process_id(), 1u);
    EXPECT_FALSE(fcfs.isEmpty());
}

TEST_F(FCFSTest, FCFS_removeProcess_RemoveProcess) 
{
    fcfs.addProcess(&p1);
    fcfs.addProcess(&p2);
    fcfs.removeProcess(&p1);
    EXPECT_EQ(fcfs.getNext(0)->get_process_id(), 2u);
}

TEST_F(FCFSTest, FCFS_Properties) 
{
    EXPECT_FALSE(fcfs.usesQuantum());
    EXPECT_FALSE(fcfs.supportsAging());
    std::vector<Processor> procs;
    EXPECT_EQ(fcfs.shouldPriorityPreempt(&p1, procs, 0), nullptr);

    auto agingCandidate = fcfs.getNextAgingPreemptionCandidate(2, nullptr, 2, 2);
    EXPECT_EQ(agingCandidate.first, nullptr);
    EXPECT_EQ(agingCandidate.second, ULLONG_MAX);
}

// =========== SRTFAlgorithm tests ===========

static Process makeProcSRTF(unsigned int id, unsigned int remaining, unsigned int burst, unsigned int release = 0) 
{
    std::vector<unsigned int> exec{burst};
    std::vector<unsigned int> sys{};
    Process p(id, release, 256, exec, sys, /*priority which does not matter*/1);
    p.set_state(ProcessState::READY);
    p.set_remaining_time(remaining);
    return p;
}

class SRTFTest : public ::testing::Test 
{
protected:
    SRTFAlgorithm srtf;
    SRTFTest() {}
    void SetUp() override 
    {
        EXPECT_EQ(srtf.getName(), "Shortest Remaining Time First");
    }
};

TEST_F(SRTFTest, SRTF_isEmpty_IsEmptyInitially) 
{
    EXPECT_TRUE(srtf.isEmpty());
}

TEST_F(SRTFTest, SRTF_getNext_ReturnsNullWhenEmpty) 
{
    EXPECT_EQ(srtf.getNext(0), nullptr);
}

TEST_F(SRTFTest, SRTF_getNext_PicksShortestRemaining) 
{
    Process p1 = makeProcSRTF(1, /*remaining*/20, /*burst*/20);
    Process p2 = makeProcSRTF(2, /*remaining*/5,  /*burst*/5);   // shortest
    Process p3 = makeProcSRTF(3, /*remaining*/12, /*burst*/12);
    srtf.addProcess(&p1);
    srtf.addProcess(&p2);
    srtf.addProcess(&p3);
    EXPECT_EQ(srtf.getNext(0)->get_process_id(), 2u);   // p2 shortest, regardless of insert order
}

TEST_F(SRTFTest, SRTF_getBestCandidate_UsesBurstWhenRemainingTimeEqual0) 
{
    // remaining_time 0 - "not started" - uses the CPU burst length instead
    Process p1 = makeProcSRTF(1, /*remaining*/0, /*burst*/30);
    Process p2 = makeProcSRTF(2, /*remaining*/0, /*burst*/8);   // shorter burst
    srtf.addProcess(&p1);
    srtf.addProcess(&p2);
    EXPECT_EQ(srtf.getBestCandidate(0)->get_process_id(), 2u);
}

TEST_F(SRTFTest, SRTF_getBestCandidate_RemainingTimeEqualTieBreakByReleaseTime) 
{
    // equal remaining - earlier release wins
    Process p1 = makeProcSRTF(1, /*remaining*/10, /*burst*/10, /*release*/5);
    Process p2 = makeProcSRTF(2, /*remaining*/10, /*burst*/10, /*release*/2);  // earlier
    srtf.addProcess(&p1);
    srtf.addProcess(&p2);
    EXPECT_EQ(srtf.getBestCandidate(0)->get_process_id(), 2u);
}

TEST_F(SRTFTest, SRTF_getBestCandidate_RemainingTimeEqualTieBreakByPidWhenSameRelease) 
{
    // equal remaining AND equal release - lower pid wins
    Process p1 = makeProcSRTF(1, /*remaining*/10, /*burst*/10, /*release*/0);  // lower pid
    Process p2 = makeProcSRTF(2, /*remaining*/10, /*burst*/10, /*release*/0);
    srtf.addProcess(&p2);   // insert p2 first to prove order doesn't matter
    srtf.addProcess(&p1);
    EXPECT_EQ(srtf.getBestCandidate(0)->get_process_id(), 1u);
}

TEST_F(SRTFTest, SRTF_getBestCandidate_DoesNotRemove) 
{
    Process p1 = makeProcSRTF(1, 5, 5);
    srtf.addProcess(&p1);
    srtf.getBestCandidate(0);
    EXPECT_FALSE(srtf.isEmpty());   // still there
}

TEST_F(SRTFTest, SRTF_getNext_RemovesSelectedOnly) 
{
    Process p1 = makeProcSRTF(1, 20, 20);
    Process p2 = makeProcSRTF(2, 5, 5);
    srtf.addProcess(&p1);
    srtf.addProcess(&p2);
    srtf.getNext(0);                    // removes p2 (shortest)
    EXPECT_EQ(srtf.getNext(0)->get_process_id(), 1u);  // p1 remains
}

TEST_F(SRTFTest, SRTF_properties_FlagsAndName) 
{
    EXPECT_FALSE(srtf.usesQuantum());
    EXPECT_FALSE(srtf.supportsAging());

    auto agingCandidate = srtf.getNextAgingPreemptionCandidate(2, nullptr, 2, 2);
    EXPECT_EQ(agingCandidate.first, nullptr);
    EXPECT_EQ(agingCandidate.second, ULLONG_MAX);
}

TEST_F(SRTFTest, SRTF_removeProcess_RemovesSpecified) 
{
    Process p1 = makeProcSRTF(1, 10, 10);
    Process p2 = makeProcSRTF(2, 5, 5);
    Process p3 = makeProcSRTF(3, 20, 20);
    srtf.addProcess(&p1);
    srtf.addProcess(&p2);
    srtf.addProcess(&p3);

    srtf.removeProcess(&p2);                 // remove the shortest
    // p2 gone - next shortest is p1 (rem 10)
    EXPECT_EQ(srtf.getNext(0)->get_process_id(), 1u);
    EXPECT_EQ(srtf.getNext(0)->get_process_id(), 3u);
    EXPECT_TRUE(srtf.isEmpty());
}

TEST_F(SRTFTest, SRTF_removeProcess_NonexistentIsNoOp) 
{
    Process p1 = makeProcSRTF(1, 10, 10);
    Process p2 = makeProcSRTF(2, 5, 5);     // never added
    srtf.addProcess(&p1);
    srtf.removeProcess(&p2);                 // removing something not in queue
    EXPECT_FALSE(srtf.isEmpty());            // p1 still there
    EXPECT_EQ(srtf.getNext(0)->get_process_id(), 1u);
}

TEST_F(SRTFTest, SRTF_shouldPriorityPreempt_IdleCpuReturnsNullNoPreemption) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_state(ProcessorState::IDLE);         

    Process newP = makeProcSRTF(99, 0, 5);
    EXPECT_EQ(srtf.shouldPriorityPreempt(&newP, processors, 0), nullptr);
}

TEST_F(SRTFTest, SRTF_shouldPriorityPreempt_NoWorseRunningReturnsNull) 
{
    std::vector<Processor> processors{ Processor(0) };
    Process running = makeProcSRTF(1, 4, 4);
    running.set_start_time(0);
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&running);

    // newcomer burst 10; running adjusted remaining = 4 - (0-0) = 4, NOT > 10 - no preempt
    Process newP = makeProcSRTF(99, 0, 10);
    EXPECT_EQ(srtf.shouldPriorityPreempt(&newP, processors, 0), nullptr);
}

TEST_F(SRTFTest, SRTF_shouldPriorityPreempt_WorseRunningReturnsIt) 
{
    std::vector<Processor> processors{ Processor(0) };
    Process running = makeProcSRTF(1, 20, 20);
    running.set_start_time(0);
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&running);

    // newcomer burst 5; running adjusted remaining = 20 - (0-0) = 20 > 5 - preempt
    Process newP = makeProcSRTF(99, 0, 5);
    EXPECT_EQ(srtf.shouldPriorityPreempt(&newP, processors, 0), &processors[0]);
}

TEST_F(SRTFTest, SRTF_shouldPriorityPreempt_PicksWorstOfMultiple) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };

    Process r0 = makeProcSRTF(1, 15, 15);
    r0.set_start_time(0);                    // remaining+start = 15
    Process r1 = makeProcSRTF(2, 30, 30);
    r1.set_start_time(0);                    // remaining+start = 30 - worst

    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&r0);
    processors[1].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_currentProcess(&r1);

    // newcomer burst 5; both running (15, 30) > 5 - both worse - pick worst = processors[1]
    Process newP = makeProcSRTF(99, 0, 5);
    EXPECT_EQ(srtf.shouldPriorityPreempt(&newP, processors, 0), &processors[1]);
}

TEST_F(SRTFTest, SRTF_shouldPriorityPreempt_SkipsProcessorWithNonUserProcess) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };

    // proc 0: running a SYS process - not idle, but not a user process - skipped
    processors[0].set_state(ProcessorState::RUNNING_SYS_PROCESS);
    processors[0].set_currentProcess(nullptr);   // sys process; l
    // proc 1: running a user process that IS worse - should be the victim
    Process running = makeProcSRTF(1, 20, 20);
    running.set_start_time(0);
    processors[1].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_currentProcess(&running);

    Process newP = makeProcSRTF(99, 0, 5);

    EXPECT_EQ(srtf.shouldPriorityPreempt(&newP, processors, 0), &processors[1]);
}

TEST_F(SRTFTest, SRTF_shouldPriorityPreempt_KeepsExistingFirstWorstEncountered) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };

    // proc 0 encountered FIRST and is the WORST (remaining+start = 30)
    Process p0 = makeProcSRTF(1, 30, 30);
    p0.set_start_time(0);
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&p0);

    // proc 1 encountered SECOND, also worse than newcomer (15 > 5) but
    // NOT worse than p0 (15 < 30) - inner condition false - worst stays proc0
    Process p1 = makeProcSRTF(2, 15, 15);
    p1.set_start_time(0);
    processors[1].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_currentProcess(&p1);

    Process newP = makeProcSRTF(99, 0, 5);
    // both worse than 5; proc0 (30) found first stays worst; proc1 (15) doesn't replace
    EXPECT_EQ(srtf.shouldPriorityPreempt(&newP, processors, 0), &processors[0]);
}

// ========== PreemptivePriorityAlgorithm tests ===========

static Process makeProcPrio(unsigned int id, unsigned int priority, unsigned int remaining = 10, unsigned int burst = 10, unsigned int release = 0) 
{
    std::vector<unsigned int> exec{burst};
    std::vector<unsigned int> sys{};
    Process p(id, release, 256, exec, sys, priority);
    p.set_state(ProcessState::READY);
    p.set_remaining_time(remaining);
    return p;
}

class PrioTest : public ::testing::Test 
{
protected:
    PreemptivePriorityAlgorithm prio;

    PrioTest() {}
    void SetUp() override 
    {
        EXPECT_EQ(prio.getName(), "Preemptive Priority");
    }
};

TEST_F(PrioTest, PRIO_isEmpty_IsEmptyInitially) 
{
    EXPECT_TRUE(prio.isEmpty());
}

TEST_F(PrioTest, PRIO_getNext_ReturnsNullWhenEmpty) 
{
    EXPECT_EQ(prio.getNext(0), nullptr);
}

TEST_F(PrioTest, PRIO_getNext_PicksBestPriority) 
{
    Process p1 = makeProcPrio(1, 5);
    Process p2 = makeProcPrio(2, 1);   // best (lowest number)
    Process p3 = makeProcPrio(3, 8);
    prio.addProcess(&p1);
    prio.addProcess(&p2);
    prio.addProcess(&p3);
    EXPECT_EQ(prio.getNext(0)->get_process_id(), 2u);
}

TEST_F(PrioTest, PRIO_getBestCandidate_TieBreakByRemainingTime) 
{
    Process p1 = makeProcPrio(1, 3, 20, 20);
    Process p2 = makeProcPrio(2, 3, 5, 5);   // shorter
    prio.addProcess(&p1);
    prio.addProcess(&p2);
    EXPECT_EQ(prio.getBestCandidate(0)->get_process_id(), 2u);
}

TEST_F(PrioTest, PRIO_getBestCandidate_TieUsesBurstWhenRemainingZero) 
{
    // equal priority, remaining 0 - uses burst length
    Process p1 = makeProcPrio(1, 3, 0, 30);
    Process p2 = makeProcPrio(2, 3, 0, 8);    // shorter burst
    prio.addProcess(&p1);
    prio.addProcess(&p2);
    EXPECT_EQ(prio.getBestCandidate(0)->get_process_id(), 2u);
}

TEST_F(PrioTest, PRIO_getBestCandidate_TieBreakByReleaseTime) 
{
    // equal priority AND equal remaining - earlier release wins
    Process p1 = makeProcPrio(1, 3, 10, 10, 5);
    Process p2 = makeProcPrio(2, 3, 10, 10, 2);  // earlier
    prio.addProcess(&p1);
    prio.addProcess(&p2);
    EXPECT_EQ(prio.getBestCandidate(0)->get_process_id(), 2u);
}

TEST_F(PrioTest, PRIO_getBestCandidate_TieBreakByPid) 
{
    Process p1 = makeProcPrio(1, 3, 10, 10, 0);
    Process p2 = makeProcPrio(2, 3, 10, 10, 0);
    prio.addProcess(&p2);
    prio.addProcess(&p1);
    EXPECT_EQ(prio.getBestCandidate(0)->get_process_id(), 1u);
}

TEST_F(PrioTest, PRIO_getBestCandidate_DoesNotRemove) 
{
    Process p1 = makeProcPrio(1, 1);
    prio.addProcess(&p1);
    prio.getBestCandidate(0);
    EXPECT_FALSE(prio.isEmpty());
}

TEST_F(PrioTest, PRIO_removeProcess_RemovesSpecified) 
{
    Process p1 = makeProcPrio(1, 5);
    Process p2 = makeProcPrio(2, 1);   // best
    Process p3 = makeProcPrio(3, 8);
    prio.addProcess(&p1);
    prio.addProcess(&p2);
    prio.addProcess(&p3);
    prio.removeProcess(&p2);            // remove the best - next is p1 (prio 5)
    EXPECT_EQ(prio.getNext(0)->get_process_id(), 1u);
}

TEST_F(PrioTest, PRIO_removeProcess_NonexistentIsNoOp) 
{
    Process p1 = makeProcPrio(1, 5);
    Process p2 = makeProcPrio(2, 1);   // never added
    prio.addProcess(&p1);
    prio.removeProcess(&p2);
    EXPECT_EQ(prio.getNext(0)->get_process_id(), 1u);
}

TEST_F(PrioTest, PRIO_properties_FlagsAndName) 
{
    EXPECT_FALSE(prio.usesQuantum());
    EXPECT_FALSE(prio.supportsAging());

    auto agingCandidate = prio.getNextAgingPreemptionCandidate(2, nullptr, 2, 2);
    EXPECT_EQ(agingCandidate.first, nullptr);
    EXPECT_EQ(agingCandidate.second, ULLONG_MAX);
}

TEST_F(PrioTest, PRIO_shouldPriorityPreempt_IdleCpuReturnsNullNoPreemption) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_state(ProcessorState::IDLE);
    Process newP = makeProcPrio(99, 1);
    EXPECT_EQ(prio.shouldPriorityPreempt(&newP, processors, 0), nullptr);
}

TEST_F(PrioTest, PRIO_shouldPriorityPreempt_NoWorseRunningReturnsNull) 
{
    std::vector<Processor> processors{ Processor(0) };
    Process running = makeProcPrio(1, 2);
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&running);
    // newcomer prio 5 (worse); running prio 2 NOT > 5 - no preempt
    Process newP = makeProcPrio(99, 5);
    EXPECT_EQ(prio.shouldPriorityPreempt(&newP, processors, 0), nullptr);
}

TEST_F(PrioTest, PRIO_shouldPriorityPreempt_WorseRunningReturnsIt) 
{
    std::vector<Processor> processors{ Processor(0) };
    Process running = makeProcPrio(1, 9);
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&running);
    // newcomer prio 2; running prio 9 > 2 - preempt
    Process newP = makeProcPrio(99, 2);
    EXPECT_EQ(prio.shouldPriorityPreempt(&newP, processors, 0), &processors[0]);
}

TEST_F(PrioTest, PRIO_shouldPriorityPreempt_PicksWorstOfMultiple) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };
    Process p0 = makeProcPrio(1, 6);
    Process p1 = makeProcPrio(2, 9);   // worst (highest number)
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&p0);
    processors[1].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_currentProcess(&p1);
    Process newP = makeProcPrio(99, 2);
    EXPECT_EQ(prio.shouldPriorityPreempt(&newP, processors, 0), &processors[1]);
}

TEST_F(PrioTest, PRIO_shouldPriorityPreempt_SkipsProcessorWithNonUserProcess) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };
    processors[0].set_state(ProcessorState::RUNNING_SYS_PROCESS);
    processors[0].set_currentProcess(nullptr);
    Process running = makeProcPrio(1, 9);
    processors[1].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_currentProcess(&running);
    Process newP = makeProcPrio(99, 2);
    EXPECT_EQ(prio.shouldPriorityPreempt(&newP, processors, 0), &processors[1]);
}

TEST_F(PrioTest, PRIO_shouldPriorityPreempt_KeepsExistingFirstWorstEncountered) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };
    Process p0 = makeProcPrio(1, 9);   // worst, found first
    Process p1 = makeProcPrio(2, 6);   // worse than newcomer but < p0
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&p0);
    processors[1].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_currentProcess(&p1);
    Process newP = makeProcPrio(99, 2);
    EXPECT_EQ(prio.shouldPriorityPreempt(&newP, processors, 0), &processors[0]);
}

// ========== PreemptivePriorityAgingAlgorithm tests ===========
static Process makeProcAging(unsigned int id, unsigned int priority, unsigned long long startWaiting,  unsigned int remaining = 10, unsigned int burst = 10, unsigned int release = 0) 
{
    std::vector<unsigned int> exec{burst};
    std::vector<unsigned int> sys{};
    Process p(id, release, 256, exec, sys, priority);
    p.set_state(ProcessState::READY);
    p.set_remaining_time(remaining);
    p.set_start_waiting_time_in_ready_queue(startWaiting);
    return p;
}

class AgingTest : public ::testing::Test 
{
protected:
    SimulationParams params{};   // agingInterval defaults to 5
    PreemptivePriorityAgingAlgorithm aging{ params };

    AgingTest() {}
    void SetUp() override 
    {
        EXPECT_EQ(aging.getName(), "Preemptive Priority with Aging");
    }
};

TEST_F(AgingTest, AGING_isEmpty_IsEmptyInitially) 
{
    EXPECT_TRUE(aging.isEmpty());
}

TEST_F(AgingTest, AGING_getBestCandidate_ReturnsNullWhenEmpty) 
{
    EXPECT_EQ(aging.getBestCandidate(0), nullptr);
}

TEST_F(AgingTest, AGING_getNext_ReturnsNullWhenEmpty) 
{
    EXPECT_EQ(aging.getNext(0), nullptr);
}

TEST_F(AgingTest, AGING_getBestCandidate_BasePriorityWhenNoWait) 
{
    Process p1 = makeProcAging(1, 2, 0);
    Process p2 = makeProcAging(2, 5, 0);
    aging.addProcess(&p1);
    aging.addProcess(&p2);
    // at t=0 effective == base - p1 (prio 2) wins
    EXPECT_EQ(aging.getBestCandidate(0)->get_process_id(), 1u);
}

TEST_F(AgingTest, AGING_getBestCandidate_AgingBoostsLongWaiter) 
{
    Process p1 = makeProcAging(1, 2, 100); // arrived late, no boost
    Process p2 = makeProcAging(2, 5, 0);   // waiting since t=0
    aging.addProcess(&p1);
    aging.addProcess(&p2);

    // at t=100: p2 effective = 5 - (100-0)/agingInterval = 5 - 20 = floored to 1
    //           p1 effective = 2 - (100-100)/agingInterval = 2
    // p2 effective 1 < p1 effective 2 - p2 wins despite worse base priority
    EXPECT_EQ(aging.getBestCandidate(100)->get_process_id(), 2u);
}

TEST_F(AgingTest, AGING_getBestCandidate_EffectivePriorityFlooredAtOneBecauseOfNegativeAging) 
{
    // both would compute below 1 - both clamped to 1 - tie-break by remaining time
    Process p1 = makeProcAging(1, 2, 0, 20);
    Process p2 = makeProcAging(2, 2, 0, 5);  // shorter
    aging.addProcess(&p1);
    aging.addProcess(&p2);
    // at t=1000 both effective floored to 1 - equal - shorter remaining (p2) wins
    EXPECT_EQ(aging.getBestCandidate(1000)->get_process_id(), 2u);
}

TEST_F(AgingTest, AGING_getBestCandidate_TieBreakByRemainingTime) 
{
    Process p1 = makeProcAging(1, 3, 0, 20);
    Process p2 = makeProcAging(2, 3, 0, 5);
    aging.addProcess(&p1);
    aging.addProcess(&p2);
    // at t=0 equal effective (3) - shorter remaining p2
    EXPECT_EQ(aging.getBestCandidate(0)->get_process_id(), 2u);
}

TEST_F(AgingTest, AGING_getBestCandidate_TieBreakByRelease) 
{
    Process p1 = makeProcAging(1, 3, 0, 10, 10, 5);
    Process p2 = makeProcAging(2, 3, 0, 10, 10, 2);
    aging.addProcess(&p1);
    aging.addProcess(&p2);
    EXPECT_EQ(aging.getBestCandidate(0)->get_process_id(), 2u);
}

TEST_F(AgingTest, AGING_getBestCandidate_TieBreakByPid) 
{
    Process p1 = makeProcAging(1, 3, 0, 10, 10, 0);
    Process p2 = makeProcAging(2, 3, 0, 10, 10, 0);
    aging.addProcess(&p2);
    aging.addProcess(&p1);
    EXPECT_EQ(aging.getBestCandidate(0)->get_process_id(), 1u);
}

TEST_F(AgingTest, AGING_getBestCandidate_TieUsesBurstWhenRemainingTimeIs0) 
{
    Process p1 = makeProcAging(1, 3, 0, 0, 30);
    Process p2 = makeProcAging(2, 3, 0, 0, 8);  // shorter burst

    aging.addProcess(&p1);
    aging.addProcess(&p2);

    // both effective = 3, equal - remaining_time==0 for both - use burst:
    // p1 burst 30, p2 burst 8 - p2 shorter - wins
    EXPECT_EQ(aging.getBestCandidate(0)->get_process_id(), 2u);
}

TEST_F(AgingTest, AGING_getNext_RemovesSelected) 
{
    Process p1 = makeProcAging(1, 5, 0);
    Process p2 = makeProcAging(2, 1, 0);
    aging.addProcess(&p1);
    aging.addProcess(&p2);
    aging.getNext(0);                  // removes p2 (best)
    EXPECT_EQ(aging.getNext(0)->get_process_id(), 1u);
}

TEST_F(AgingTest, AGING_removeProcess_RemovesSpecified) 
{
    Process p1 = makeProcAging(1, 5, 0);
    Process p2 = makeProcAging(2, 1, 0);
    aging.addProcess(&p1);
    aging.addProcess(&p2);
    aging.removeProcess(&p2);
    EXPECT_EQ(aging.getNext(0)->get_process_id(), 1u);
}

TEST_F(AgingTest, AGING_properties_FlagsAndName) 
{
    EXPECT_FALSE(aging.usesQuantum());
    EXPECT_TRUE(aging.supportsAging());     // the one that returns TRUE
}

TEST_F(AgingTest, AGING_shouldPriorityPreempt_IdleCpuReturnsNullNoPreemption) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_state(ProcessorState::IDLE);
    Process newP = makeProcAging(99, 1, 0);
    EXPECT_EQ(aging.shouldPriorityPreempt(&newP, processors, 0), nullptr);
}

TEST_F(AgingTest, AGING_shouldPriorityPreempt_NoWorseRunningReturnsNull) 
{
    std::vector<Processor> processors{ Processor(0) };
    Process running = makeProcAging(1, 2, 0);
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&running);
    Process newP = makeProcAging(99, 5, 0);  // worse; running 2 NOT > 5
    EXPECT_EQ(aging.shouldPriorityPreempt(&newP, processors, 0), nullptr);
}

TEST_F(AgingTest, AGING_shouldPriorityPreempt_WorseRunningReturnsIt) 
{
    std::vector<Processor> processors{ Processor(0) };
    Process running = makeProcAging(1, 9, 0);
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&running);
    Process newP = makeProcAging(99, 2, 0);  // running 9 > 2 - preempt
    EXPECT_EQ(aging.shouldPriorityPreempt(&newP, processors, 0), &processors[0]);
}

TEST_F(AgingTest, AGING_shouldPriorityPreempt_PicksWorstOfMultiple) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };
    Process p0 = makeProcAging(1, 6, 0);
    Process p1 = makeProcAging(2, 9, 0);   // worst
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&p0);
    processors[1].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_currentProcess(&p1);
    Process newP = makeProcAging(99, 2, 0);
    EXPECT_EQ(aging.shouldPriorityPreempt(&newP, processors, 0), &processors[1]);
}

TEST_F(AgingTest, AGING_shouldPriorityPreempt_SkipsProcessorWithNonUserProcess) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };
    processors[0].set_state(ProcessorState::RUNNING_SYS_PROCESS);
    processors[0].set_currentProcess(nullptr);
    Process running = makeProcAging(1, 9, 0);
    processors[1].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_currentProcess(&running);
    Process newP = makeProcAging(99, 2, 0);
    EXPECT_EQ(aging.shouldPriorityPreempt(&newP, processors, 0), &processors[1]);
}

TEST_F(AgingTest, AGING_shouldPriorityPreempt_KeepsExistingFirstWorstEncountered) 
{
    std::vector<Processor> processors{ Processor(0), Processor(1) };
    Process p0 = makeProcAging(1, 9, 0);   // worst, found first
    Process p1 = makeProcAging(2, 6, 0);   // worse than newcomer but < p0
    processors[0].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[0].set_currentProcess(&p0);
    processors[1].set_state(ProcessorState::RUNNING_USER_PROCESS);
    processors[1].set_currentProcess(&p1);
    Process newP = makeProcAging(99, 2, 0);
    EXPECT_EQ(aging.shouldPriorityPreempt(&newP, processors, 0), &processors[0]);
}

TEST_F(AgingTest, AGING_getNextAgingPreemptionCandidate_NullRunningReturnsNull)
{
    Process p1 = makeProcAging(1, 6, 0);
    aging.addProcess(&p1);

    auto res = aging.getNextAgingPreemptionCandidate(0, nullptr, 1, 5);
    EXPECT_EQ(res.first, nullptr);
    EXPECT_EQ(res.second, ULLONG_MAX);
}

TEST_F(AgingTest, AGING_getNextAgingPreemptionCandidate_EmptyQueueReturnsNull)
{
    Process running = makeProcAging(1, 5, 0);

    auto res = aging.getNextAgingPreemptionCandidate(0, &running, 1, 5);
    EXPECT_EQ(res.first, nullptr);
    EXPECT_EQ(res.second, ULLONG_MAX);
}

TEST_F(AgingTest, AGING_getNextAgingPreemptionCandidate_NullEntrySkipped)
{
    Process running = makeProcAging(1, 5, 0);
    Process waiting = makeProcAging(2, 6, 0); // diff = 6-5+1 = 2 -> agingTime = 0 + 2*5 = 10
    aging.addProcess(nullptr);
    aging.addProcess(&waiting);

    auto res = aging.getNextAgingPreemptionCandidate(0, &running, 1, 5);
    EXPECT_EQ(res.first, &waiting);
    EXPECT_EQ(res.second, 10ull);
}

TEST_F(AgingTest, AGING_getNextAgingPreemptionCandidate_PriorityDiffNonPositiveSkipped)
{
    Process running = makeProcAging(1, 5, 0);
    Process waiting = makeProcAging(2, 4, 0); // diff = 4-5+1 = 0 -> not eligible
    aging.addProcess(&waiting);

    auto res = aging.getNextAgingPreemptionCandidate(0, &running, 1, 5);
    EXPECT_EQ(res.first, nullptr);
    EXPECT_EQ(res.second, ULLONG_MAX);
}

TEST_F(AgingTest, AGING_getNextAgingPreemptionCandidate_AgingTimeNotInFutureSkipped)
{
    Process running = makeProcAging(1, 5, 0);
    Process waiting = makeProcAging(2, 7, 0); // diff = 7-5+0 = 2 -> agingTime = 0 + 2*5 = 10
    aging.addProcess(&waiting);

    // currentTime 10 == agingTime 10 -> skipped
    auto res = aging.getNextAgingPreemptionCandidate(10, &running, 0, 5);
    EXPECT_EQ(res.first, nullptr);
    EXPECT_EQ(res.second, ULLONG_MAX);
}

TEST_F(AgingTest, AGING_getNextAgingPreemptionCandidate_SelectsSingleEligible)
{
    Process running = makeProcAging(1, 5, 0);
    Process waiting = makeProcAging(2, 6, 0); // diff = 2 -> agingTime = 10
    aging.addProcess(&waiting);

    auto res = aging.getNextAgingPreemptionCandidate(0, &running, 1, 5);
    EXPECT_EQ(res.first, &waiting);
    EXPECT_EQ(res.second, 10ull);
}

TEST_F(AgingTest, AGING_getNextAgingPreemptionCandidate_KeepsEarliestWhenLaterIsLater)
{
    Process running = makeProcAging(1, 5, 0);
    Process a = makeProcAging(2, 6, 0); // diff 2 -> agingTime 10 (added first)
    Process b = makeProcAging(3, 7, 0); // diff 3 -> agingTime 15 (added second, not better)
    aging.addProcess(&a);
    aging.addProcess(&b);

    auto res = aging.getNextAgingPreemptionCandidate(0, &running, 1, 5);
    EXPECT_EQ(res.first, &a);
    EXPECT_EQ(res.second, 10ull);
}

TEST_F(AgingTest, AGING_getNextAgingPreemptionCandidate_ReplacesWhenLaterIsEarlier)
{
    Process running = makeProcAging(1, 5, 0);
    Process b = makeProcAging(2, 7, 0); // diff 3 -> agingTime 15 (added first)
    Process a = makeProcAging(3, 6, 0); // diff 2 -> agingTime 10 (added second, better)
    aging.addProcess(&b);
    aging.addProcess(&a);

    auto res = aging.getNextAgingPreemptionCandidate(0, &running, 1, 5);
    EXPECT_EQ(res.first, &a);
    EXPECT_EQ(res.second, 10ull);
}