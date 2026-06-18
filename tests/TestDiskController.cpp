#include <gtest/gtest.h>
#include "../inc/DiskController.hpp"
#include "../inc/Event.hpp"
#include <vector>

static Process makeProc(unsigned int id, unsigned int memory) 
{
    std::vector<unsigned int> exec{10};
    std::vector<unsigned int> sys{};
    Process p(id, 0, memory, exec, sys, 1);
    return p;
}

class DiskControllerTest : public ::testing::Test 
{
protected:
    std::vector<Event> pushed;
    std::function<void(Event)> capture = [this](Event e){ pushed.push_back(e); };
};

TEST_F(DiskControllerTest, DC_getTransferTime_CeilingDivisionExact) 
{
    DiskController dc(100);
    Process p = makeProc(1, 200); // 200 / 100 = 2 exactly
    EXPECT_EQ(dc.getTransferTime(&p), 2ull);
}

TEST_F(DiskControllerTest, DC_getTransferTime_CeilingDivisionRoundsUp) 
{
    DiskController dc(100);
    Process p = makeProc(1, 250);  // (250+99)/100 = 3 (rounds up)
    EXPECT_EQ(dc.getTransferTime(&p), 3ull);
}

TEST_F(DiskControllerTest, DC_requestTransfer_NotBusyPushesEvent) 
{
    DiskController dc(100);
    Process p = makeProc(1, 200);
    dc.requestTransfer(&p, 10, capture);
    EXPECT_TRUE(dc.isBusy());
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_type(), EventType::LOAD_FROM_DISK_DONE);
    EXPECT_EQ(pushed[0].get_time(), 10ull + 2ull); // currentTime + transferTime
}

TEST_F(DiskControllerTest, DC_requestTransfer_BusyQueuesEvent) 
{
    DiskController dc(100);
    Process p1 = makeProc(1, 200);
    Process p2 = makeProc(2, 200);
    dc.requestTransfer(&p1, 0, capture); // p1 starts, busy now
    pushed.clear();
    dc.requestTransfer(&p2, 5, capture); // busy - p2 queued
    EXPECT_TRUE(dc.isBusy());
    EXPECT_TRUE(pushed.empty()); // nothing pushed for p2
}

TEST_F(DiskControllerTest, DC_onTransferDone_EmptyQueueGoesIdle) 
{
    DiskController dc(100);
    Process p = makeProc(1, 200);
    dc.requestTransfer(&p, 0, capture); // busy
    pushed.clear();
    dc.onTransferDone(&p, 2, capture); // queue empty - startNextTransfer does nothing
    EXPECT_FALSE(dc.isBusy());
    EXPECT_TRUE(pushed.empty());
}

TEST_F(DiskControllerTest, DC_onTransferDone_NonEmptyQueueStartsNext) 
{
    DiskController dc(100);
    Process p1 = makeProc(1, 200);
    Process p2 = makeProc(2, 300); // queued; transfer time 3
    dc.requestTransfer(&p1, 0, capture); // p1 starts, busy
    dc.requestTransfer(&p2, 0, capture); // p2 queued
    pushed.clear();
    dc.onTransferDone(&p1, 2, capture); // p1 done - start p2
    EXPECT_TRUE(dc.isBusy()); // busy again with p2
    ASSERT_EQ(pushed.size(), 1u);
    EXPECT_EQ(pushed[0].get_process()->get_process_id(), 2u);
    EXPECT_EQ(pushed[0].get_time(), 2ull + 3ull); // currentTime + p2 transfer time
}

TEST_F(DiskControllerTest, DC_isBusy_FalseInitially) 
{
    DiskController dc(100);
    EXPECT_FALSE(dc.isBusy());
}