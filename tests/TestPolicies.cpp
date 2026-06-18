#include <gtest/gtest.h>
#include "../inc/Process.hpp"
#include "../inc/LRUPolicy.hpp"
#include "../inc/SievePolicy.hpp"

// helper: build a resident process, loaded at t=0, in a given state
static Process makeProc(unsigned int id, ProcessState state,
                        unsigned int memory = 256) {
    std::vector<unsigned int> exec{100};   // one long burst; content irrelevant to policy
    std::vector<unsigned int> sys{};
    Process p(id, /*release*/0, memory, exec, sys, /*priority*/1);
    p.set_state(state);
    p.set_loaded_into_ram_time(0);
    return p;
}

// ---------- LRU ----------
class LRUPolicyTest : public ::testing::Test 
{
protected:
    LRUPolicy lru{0};
    Process p1 = makeProc(1, ProcessState::READY);
    Process p2 = makeProc(2, ProcessState::READY);
    Process p3 = makeProc(3, ProcessState::READY);

    LRUPolicyTest() {}

    void SetUp() override 
    {
        EXPECT_EQ(lru.getName(), "LRU");
    }
};

TEST_F(LRUPolicyTest, getVictimLRU_onProcessUsedLRU_onProcessInsertedLRU_EvictsLeastRecentlyUsed) 
{
    lru.onProcessInserted(&p1);
    lru.onProcessInserted(&p2);
    lru.onProcessInserted(&p3);
    lru.onProcessUsed(&p1);
    lru.onProcessUsed(&p2);
    lru.onProcessUsed(&p3);              // use order p1,p2,p3 - p1 oldest use
    ASSERT_NE(lru.getVictim(100), nullptr);
    EXPECT_EQ(lru.getVictim(100)->get_process_id(), 1u);
}

TEST_F(LRUPolicyTest, getVictimLRU_onProcessInsertedLRU_onProcessInsertedLRU_NeverEvictsRunningAndMinResidencyRespected) 
{
    p1.set_state(ProcessState::RUNNING);
    lru.onProcessInserted(&p1);
    lru.onProcessInserted(&p2);
    Process* v = lru.getVictim(100);
    ASSERT_NE(v, nullptr);
    EXPECT_NE(v->get_process_id(), 1u);   // running excluded
}

TEST_F(LRUPolicyTest, getVictimLRU_onProcessInsertedLRU_onProcessInsertedLRU_MinResidencyNotRespectedReturnsNull) 
{
    LRUPolicy l{50};              // min residency 50
    p1.set_loaded_into_ram_time(0); // resident since 0 - at t=30, age 30 < 50, NOT evictable
    p2.set_loaded_into_ram_time(0);
    l.onProcessInserted(&p1);
    l.onProcessInserted(&p2);
    EXPECT_EQ(l.getVictim(30), nullptr);  // too fresh, skipped
}

TEST_F(LRUPolicyTest, getVictimLRU_onProcessInsertedLRU_onProcessInsertedLRU_OnlyRunningResidentReturnsNull) 
{
    p1.set_state(ProcessState::RUNNING);
    lru.onProcessInserted(&p1);
    EXPECT_EQ(lru.getVictim(100), nullptr);
}

TEST_F(LRUPolicyTest, getVictimLRU_OnSyscallResidentIsEvictable)
{
    p1.set_state(ProcessState::RUNNING); // not evictable, exercises READY==false || ON_SYSCALL==false
    p2.set_state(ProcessState::ON_SYSCALL); // evictable via the ON_SYSCALL branch
    lru.onProcessInserted(&p1);
    lru.onProcessInserted(&p2);
    Process* v = lru.getVictim(100); // min residency 0, age 100 >= 0
    ASSERT_NE(v, nullptr);
    EXPECT_EQ(v->get_process_id(), 2u);
}

TEST_F(LRUPolicyTest, onProcessEvictedLRU_EvictsAndRemovesFromTracking)
{
    lru.onProcessInserted(&p1);
    lru.onProcessInserted(&p2);
    lru.onProcessInserted(&p3);
    Process* v = lru.getVictim(100);
    ASSERT_NE(v, nullptr);
    EXPECT_EQ(v->get_process_id(), 1u);
    lru.onProcessEvicted(v);
    EXPECT_EQ(lru.getVictim(100)->get_process_id(), 2u); // p1 evicted, p2 now oldest
}

// ---------- SIEVE ----------
class SievePolicyTest : public ::testing::Test 
{
protected:
    SievePolicy sieve{0};
    Process p1 = makeProc(1, ProcessState::READY);
    Process p2 = makeProc(2, ProcessState::READY);
    Process p3 = makeProc(3, ProcessState::READY);

    SievePolicyTest() {}

    void SetUp() override 
    {
        EXPECT_EQ(sieve.getName(), "SIEVE");
    }
};

TEST_F(SievePolicyTest, getVictimSIEVE_CanEvictOnSyscall) 
{
    p1.set_state(ProcessState::ON_SYSCALL);
    sieve.onProcessInserted(&p1);
    Process* v = sieve.getVictim(100);
    ASSERT_NE(v, nullptr);
    EXPECT_EQ(v->get_process_id(), 1u);
}

TEST_F(SievePolicyTest, getVictimSIEVE_NeverEvictsRunning) 
{
    p1.set_state(ProcessState::RUNNING);
    sieve.onProcessInserted(&p1);
    sieve.onProcessInserted(&p2);
    Process* v = sieve.getVictim(100);
    ASSERT_NE(v, nullptr);
    EXPECT_NE(v->get_process_id(), 1u);
}

TEST_F(SievePolicyTest, getVictimSIEVE_onProcessEvicted_EvictAfterEvictDoesNotDangle) 
{
    // exercises the hand-repair fix: evict, then evict again
    sieve.onProcessInserted(&p1);
    sieve.onProcessInserted(&p2);
    sieve.onProcessInserted(&p3);
    Process* v1 = sieve.getVictim(100);
    ASSERT_NE(v1, nullptr);
    sieve.onProcessEvicted(v1);
    v1->set_state(ProcessState::SUSPENDED);   // no longer resident
    Process* v2 = sieve.getVictim(100);       // must not crash / dangle
    SUCCEED();                                // reaching here without UB is the test
}

TEST_F(SievePolicyTest, getVictimSIEVE_SkipsVisitedThenEvictsUnvisited) 
{
    sieve.onProcessInserted(&p1);   // fifo head-tail: p3, p2, p1  (p1 oldest)
    sieve.onProcessInserted(&p2);
    sieve.onProcessInserted(&p3);
    sieve.onProcessUsed(&p1);       // p1 visited=1 (recently used)
    // p2, p3 visited=0
    // sweep from tail (p1): visited=1 - reset to 0, advance to p2 (visited=0) - evict p2
    Process* v = sieve.getVictim(100);
    ASSERT_NE(v, nullptr);
    EXPECT_EQ(v->get_process_id(), 2u);
    EXPECT_FALSE(p1.get_visited());   // p1's bit was reset by the sweep
}

TEST_F(SievePolicyTest, getVictimSIEVE_AllVisitedRequiresSecondPass) 
{
    sieve.onProcessInserted(&p1);
    sieve.onProcessInserted(&p2);
    sieve.onProcessUsed(&p1);
    sieve.onProcessUsed(&p2);       // both visited=1
    // pass 1: p1 reset, p2 reset; pass 2: p1 (oldest, now 0) evicted
    Process* v = sieve.getVictim(100);
    ASSERT_NE(v, nullptr);
    EXPECT_EQ(v->get_process_id(), 1u);   // oldest evicted after reset
}

TEST_F(SievePolicyTest, getVictimSIEVE_RespectsMinResidency) 
{
    SievePolicy s{50};              // min residency 50
    p1.set_loaded_into_ram_time(0); // resident since 0 - at t=60, age 60 ≥ 50, evictable
    p2.set_loaded_into_ram_time(55);// resident since 55 - at t=60, age 5 < 50, NOT evictable
    s.onProcessInserted(&p1);
    s.onProcessInserted(&p2);
    Process* v = s.getVictim(60);
    ASSERT_NE(v, nullptr);
    EXPECT_EQ(v->get_process_id(), 1u);   // p2 too fresh, skipped
}

TEST_F(SievePolicyTest, getVictimSIEVE_NoEvictableReturnsNullForNotRespectingMinResidency) 
{
    SievePolicy s{100};
    p1.set_loaded_into_ram_time(90);
    s.onProcessInserted(&p1);
    EXPECT_EQ(s.getVictim(95), nullptr);  // age 5 < 100
}

TEST_F(SievePolicyTest, getVictimSIEVE_EmptyFifoReturnsNull) 
{
    // no inserts at all
    EXPECT_EQ(sieve.getVictim(100), nullptr);
}

TEST_F(SievePolicyTest, getVictimSIEVE_SweepStartAtBeginningAndFirstProcessNonEvictable) 
{
    sieve.onProcessInserted(&p1);   // tail / oldest — make this the eventual victim
    sieve.onProcessInserted(&p2);
    sieve.onProcessInserted(&p3);   // head / newest

    sieve.hand = sieve.fifo.begin(); // start at p3 (head)
    sieve.handValid = true;

    p3.set_state(ProcessState::RUNNING);  // p3 at begin is non-evictable - skip + wrap
    // p2, p1 evictable visited=0
    Process* v = sieve.getVictim(100);
    ASSERT_NE(v, nullptr);
    EXPECT_NE(v->get_process_id(), 3u);   // never the running one; sweep skipped it and wrapped
}

TEST_F(SievePolicyTest, onProcessEvictedSIEVE_NewHandValidAfterEvictingHand) 
{
    sieve.onProcessInserted(&p1);
    sieve.onProcessInserted(&p2);
    sieve.onProcessInserted(&p3);
    Process* v1 = sieve.getVictim(100);   // sets hand
    ASSERT_NE(v1, nullptr);
    sieve.onProcessEvicted(v1);           // repairs hand off the erased node
    v1->set_state(ProcessState::SUSPENDED);
    Process* v2 = sieve.getVictim(100);   // must pick a valid different victim, no UB
    ASSERT_NE(v2, nullptr);
    EXPECT_NE(v2->get_process_id(), v1->get_process_id());
}

TEST_F(SievePolicyTest, onProcessEvictedSIEVE_HandRepairSizeOne) 
{
    sieve.onProcessInserted(&p1);
    sieve.getVictim(100);
    ASSERT_TRUE(sieve.handValid);
    ASSERT_EQ(*sieve.hand, &p1);
    sieve.onProcessEvicted(&p1);          // fifo.size()==1 branch
    EXPECT_FALSE(sieve.handValid);
}

TEST_F(SievePolicyTest, onProcessEvictedSIEVE_HandRepairSizeGreaterThanOneAndHandNotAtBegin) 
{
    sieve.onProcessInserted(&p1);
    sieve.onProcessInserted(&p2);
    sieve.onProcessInserted(&p3);
    sieve.getVictim(100);
    ASSERT_TRUE(sieve.handValid);
    Process* target = *sieve.hand;        // the process the hand points at
    sieve.onProcessEvicted(target);       // fifo.size()==3 (>1) branch
    EXPECT_TRUE(sieve.handValid);
}

TEST_F(SievePolicyTest, onProcessEvictedSIEVE_HandRepairSizeGreaterThanOneAndHandAtBegin)
{
    sieve.onProcessInserted(&p1);   // p1 pushed front - p1 at begin
    sieve.onProcessInserted(&p2);   // p2 pushed front - p2 now at begin, p1 second
    sieve.onProcessInserted(&p3);   // p3 at begin; order head-tail: p3, p2, p1

    // force the hand to point at the head (fifo.begin())
    sieve.hand = sieve.fifo.begin();   // *hand == p3 (newest)
    sieve.handValid = true;

    Process* headProc = *sieve.fifo.begin();   // p3
    // evict the hand's target while size > 1 - enters the (hand == begin) wrap branch
    sieve.onProcessEvicted(headProc);

    EXPECT_TRUE(sieve.handValid);              // hand wrapped to prev(end()) = new tail
    // after erasing p3, fifo is p2,p1; hand should now point at the last element (p1)
    EXPECT_EQ(*sieve.hand, &p1);
}

TEST_F(SievePolicyTest, onProcessEvictedSIEVE_EvictingNonHandProcessLeavesHandUntouched) 
{
    sieve.onProcessInserted(&p1);
    sieve.onProcessInserted(&p2);
    sieve.onProcessInserted(&p3);
    sieve.getVictim(100);                 // sets hand at some position
    ASSERT_TRUE(sieve.handValid);
    // pick a process that is NOT the hand target
    Process* other = *std::prev(sieve.hand);
    sieve.onProcessEvicted(other);        // *hand != p - branch does nothing
    EXPECT_TRUE(sieve.handValid);
    EXPECT_EQ(*sieve.hand, &p2);   // hand unchanged
}

TEST_F(SievePolicyTest, onProcessEvictedSIEVE_EvictWhenHandNeverSet) 
{
    sieve.onProcessInserted(&p1);
    sieve.onProcessInserted(&p2);
    // NO getVictim call - handValid is still false
    sieve.onProcessEvicted(&p1);        // handValid==false - short-circuits, no repair
    // p1 removed, no crash, hand still invalid
    EXPECT_FALSE(sieve.handValid);
    // fifo should still contain p2
    Process* v = sieve.getVictim(100);
    ASSERT_NE(v, nullptr);
    EXPECT_EQ(v->get_process_id(), 2u);
}