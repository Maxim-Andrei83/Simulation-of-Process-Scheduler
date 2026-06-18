#include "../inc/MemoryManager.hpp"
#include "./Mocks/ReplacementPolicyMock.hpp"
#include <memory>

static Process makeProc(unsigned int id, unsigned int memory, ProcessState state = ProcessState::READY)
{
    std::vector<unsigned int> exec{10};
    std::vector<unsigned int> sys{};
    Process p(id, 0, memory, exec, sys, 1);
    p.set_state(state);
    return p;
}

class MemoryManagerTest : public ::testing::Test
{
protected:
    std::unique_ptr<MockPolicy> policy = std::make_unique<MockPolicy>();
    MemoryManager mm{768, policy.get()};
};

TEST_F(MemoryManagerTest, MM_load_NotifiesPolicyOnInsert)
{
    Process p = makeProc(1, 256);

    EXPECT_CALL(*policy, onProcessInserted(&p)).Times(1);

    mm.load(&p, 10);
    EXPECT_TRUE(mm.isInRAM(&p));
    EXPECT_EQ(p.get_loaded_into_ram_time(), 10ull);
}

TEST_F(MemoryManagerTest, MM_evict_NotifiesPolicyOnEvict) 
{
    Process p = makeProc(1, 256);

    EXPECT_CALL(*policy, onProcessInserted(&p)).Times(1);
    EXPECT_CALL(*policy, onProcessEvicted(&p)).Times(1);

    mm.load(&p, 0);
    mm.evict(&p);
    EXPECT_FALSE(mm.isInRAM(&p));
    EXPECT_EQ(mm.getAvailableRAM(), 768u);
}

TEST_F(MemoryManagerTest, MM_getVictim_DelegatesToPolicy) 
{
    Process p = makeProc(1, 256);

    EXPECT_CALL(*policy, getVictim(100)).WillOnce(Return(&p));
    
    EXPECT_EQ(mm.getVictim(100), &p);
}

TEST_F(MemoryManagerTest, MM_onProcessUsed_DelegatesToPolicy) 
{
    Process p = makeProc(1, 256);

    EXPECT_CALL(*policy, onProcessUsed(&p)).Times(1);

    mm.onProcessUsed(&p);
}

TEST_F(MemoryManagerTest, MM_canFit_TrueWhenFits) 
{
    Process p = makeProc(1, 256);
    EXPECT_TRUE(mm.canFit(&p)); // 256 <= 768
}

TEST_F(MemoryManagerTest, MM_canFit_TrueAtExactBoundary) 
{
    Process p = makeProc(1, 768);
    EXPECT_TRUE(mm.canFit(&p)); // 768 <= 768 (boundary)
}

TEST_F(MemoryManagerTest, MM_canFit_FalseWhenPartiallyFull) 
{
    Process a = makeProc(1, 512);
    EXPECT_CALL(*policy, onProcessInserted(&a)).Times(1);
    mm.load(&a, 0); // usedRAM = 512
    Process b = makeProc(2, 300);
    EXPECT_FALSE(mm.canFit(&b)); // 512 + 300 = 812 > 768
}

TEST_F(MemoryManagerTest, MM_isInRAM_TrueWhenLoadedIntoRAM) 
{
    Process p = makeProc(1, 256);
    EXPECT_CALL(*policy, onProcessInserted(&p)).Times(1);
    mm.load(&p, 0);
    EXPECT_TRUE(mm.isInRAM(&p)); // id matches - true branch
}

TEST_F(MemoryManagerTest, MM_isInRAM_FalseWhenNotLoadedIntoRAM) 
{
    Process p = makeProc(1, 256);
    EXPECT_FALSE(mm.isInRAM(&p)); // empty inRAM - loop never matches
}

TEST_F(MemoryManagerTest, MM_isInRAM_CurrentProcessIsNotInRAM) 
{
    Process a = makeProc(1, 256);
    Process b = makeProc(2, 256);
    EXPECT_CALL(*policy, onProcessInserted(&a)).Times(1);
    mm.load(&a, 0);
    EXPECT_FALSE(mm.isInRAM(&b)); // id doesn't match - false branch
}

TEST_F(MemoryManagerTest, MM_hasSuspended_FalseWhenEmpty) 
{
    EXPECT_FALSE(mm.hasSuspended());
}

TEST_F(MemoryManagerTest, MM_hasSuspended_TrueAfterAdd) 
{
    Process p = makeProc(1, 256);
    mm.addSuspended(&p);
    EXPECT_TRUE(mm.hasSuspended());
}

TEST_F(MemoryManagerTest, MM_getSuspended_ReturnsFifoAndRemoves) 
{
    Process p1 = makeProc(1, 256);
    Process p2 = makeProc(2, 256);
    mm.addSuspended(&p1);
    mm.addSuspended(&p2);
    EXPECT_EQ(mm.getSuspended(), &p1);
    EXPECT_EQ(mm.getSuspended(), &p2);
    EXPECT_FALSE(mm.hasSuspended());
}

TEST_F(MemoryManagerTest, MM_getProcessesThatFit_ReturnsAllThatFit) 
{
    Process p1 = makeProc(1, 256);
    Process p2 = makeProc(2, 256);
    mm.addSuspended(&p1);
    mm.addSuspended(&p2);
    auto fit = mm.getProcessesThatFit(); // 256+256 = 512 <= 768
    ASSERT_EQ(fit.size(), 2u);
    EXPECT_EQ(fit[0]->get_process_id(), 1u);
    EXPECT_EQ(fit[1]->get_process_id(), 2u);
    EXPECT_FALSE(mm.hasSuspended()); // both erased
}

TEST_F(MemoryManagerTest, MM_getProcessesThatFit_SkipsProcessesOnSyscall) 
{
    Process blocked = makeProc(1, 256, ProcessState::ON_SYSCALL);
    Process ready   = makeProc(2, 256, ProcessState::READY);
    mm.addSuspended(&blocked);
    mm.addSuspended(&ready);
    auto fit = mm.getProcessesThatFit();
    ASSERT_EQ(fit.size(), 1u);
    EXPECT_EQ(fit[0]->get_process_id(), 2u); // only the READY one
    EXPECT_TRUE(mm.hasSuspended()); // blocked one still suspended
}

TEST_F(MemoryManagerTest, MM_getProcessesThatFit_SkipsProcessesOnLoading) 
{
    Process blocked = makeProc(1, 256, ProcessState::LOADING);
    Process ready   = makeProc(2, 256, ProcessState::READY);
    mm.addSuspended(&blocked);
    mm.addSuspended(&ready);
    auto fit = mm.getProcessesThatFit();
    ASSERT_EQ(fit.size(), 1u);
    EXPECT_EQ(fit[0]->get_process_id(), 2u); // only the READY one
    EXPECT_TRUE(mm.hasSuspended()); // blocked one still suspended
}

TEST_F(MemoryManagerTest, MM_getProcessesThatFit_TakesOnlyTheFirstProcessThatFits)
{
    Process p1 = makeProc(1, 512);
    Process p2 = makeProc(2, 512); // 512+512 = 1024 > 768 - second doesn't fit
    mm.addSuspended(&p1);
    mm.addSuspended(&p2);
    auto fit = mm.getProcessesThatFit();
    ASSERT_EQ(fit.size(), 1u);
    EXPECT_EQ(fit[0]->get_process_id(), 1u); // p1 fits
    EXPECT_TRUE(mm.hasSuspended()); // p2 left in queue
}

TEST_F(MemoryManagerTest, MM_getProcessesThatFit_EmptyWhenNoneSuspended) 
{
    auto fit = mm.getProcessesThatFit();
    EXPECT_TRUE(fit.empty());
}

TEST_F(MemoryManagerTest, MM_deleteSuspendedProcess_DeleteProcessFromQueue) 
{
    Process p1 = makeProc(1, 256);
    Process p2 = makeProc(2, 256);
    Process p3 = makeProc(3, 256);
    mm.addSuspended(&p1);
    mm.addSuspended(&p2);
    mm.addSuspended(&p3);
    
    mm.deleteSuspendedProcess(&p2);
    
    auto remaining = mm.getProcessesThatFit();
    ASSERT_EQ(remaining.size(), 2u);
    EXPECT_EQ(remaining[0]->get_process_id(), 1u);
    EXPECT_EQ(remaining[1]->get_process_id(), 3u);
}