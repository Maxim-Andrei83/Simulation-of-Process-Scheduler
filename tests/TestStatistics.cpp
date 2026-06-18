#include <gtest/gtest.h>
#include "../inc/Statistics.hpp"
#include <fstream>

class StatisticsTest : public ::testing::Test 
{
protected:
    Statistics stats{1}; // 1 processor
};

TEST_F(StatisticsTest, getAvgTurnaround_getAvgResponse_getAvgWaiting_SingleProcessMetrics) 
{
    // release 0, first dispatch 2, complete 20, cpu 12
    // turnaround 20, response 2, waiting 20-12=8
    stats.recordRelease(1, 0);
    stats.recordFirstDispatch(1, 2);
    stats.recordTermination(1, 20, 12);
    stats.setEndTime(20);
    EXPECT_DOUBLE_EQ(stats.getAvgTurnaround(), 20.0);
    EXPECT_DOUBLE_EQ(stats.getAvgResponse(),    2.0);
    EXPECT_DOUBLE_EQ(stats.getAvgWaiting(),     8.0);
}

TEST_F(StatisticsTest, recordFirstDispatch_FirstDispatchRecordedOnlyOnce) 
{
    stats.recordRelease(1, 0);
    stats.recordFirstDispatch(1, 2);
    stats.recordFirstDispatch(1, 5); // should not update first dispatch time
    stats.recordTermination(1, 20, 12);
    stats.setEndTime(20);
    EXPECT_DOUBLE_EQ(stats.getAvgResponse(), 2.0); // response should be based on first dispatch (2), not second (5)
}

TEST_F(StatisticsTest, recordSwapIn_ContextSwitch_ResidentDispatch_AddBusyTime_RawCountersAccumulate) 
{
    stats.recordSwapIn();
    stats.recordSwapIn(); // 2 swap-ins

    stats.recordContextSwitch();
    stats.recordContextSwitch();
    stats.recordContextSwitch(); // 3 context switches

    stats.recordResidentDispatch();
    stats.recordResidentDispatch(); // 2 resident dispatches

    stats.addBusyTime(40);
    stats.addBusyTime(10); // 50 busy time

    EXPECT_EQ(stats.getSwapIns(),            2u);
    EXPECT_EQ(stats.getContextSwitches(),    3u);
    EXPECT_EQ(stats.getResidentDispatches(), 2u);
    EXPECT_EQ(stats.getTotalBusyTime(),      50ull);
}

TEST_F(StatisticsTest, getAvgWaiting_getAvgResponse_NoCompletedProcesses) 
{
    stats.recordRelease(1, 0);
    stats.recordFirstDispatch(1, 2);
    // never terminated
    stats.setEndTime(20);
    EXPECT_DOUBLE_EQ(stats.getAvgWaiting(), 0.0); // no completed processes, so waiting time should be 0
    EXPECT_DOUBLE_EQ(stats.getAvgResponse(), 0.0); // no completed processes, so response time should be 0
}

TEST_F(StatisticsTest, getAvgTurnaround_getAvgResponse_getAvgWaiting_NumOfProcesses0) 
{
    Statistics s{0};
    EXPECT_DOUBLE_EQ(s.getAvgTurnaround(), 0.0);
    EXPECT_DOUBLE_EQ(s.getAvgResponse(),    0.0);
    EXPECT_DOUBLE_EQ(s.getAvgWaiting(),     0.0);
}

TEST_F(StatisticsTest, getAvgTurnaround_getAvgResponse_getAvgWaiting_TwoProcessAverages) 
{
    // P1: rel0 disp1 comp10 cpu6 - TA10 resp1 wait4
    // P2: rel2 disp5 comp22 cpu10 - TA20 resp3 wait10
    stats.recordRelease(1, 0); stats.recordFirstDispatch(1, 1); stats.recordTermination(1, 10, 6);
    stats.recordRelease(2, 2); stats.recordFirstDispatch(2, 5); stats.recordTermination(2, 22, 10);
    stats.setEndTime(22);
    EXPECT_DOUBLE_EQ(stats.getAvgTurnaround(), 15.0);
    EXPECT_DOUBLE_EQ(stats.getAvgResponse(),    2.0);
    EXPECT_DOUBLE_EQ(stats.getAvgWaiting(),     7.0);
}

TEST_F(StatisticsTest, getAvgTurnaround_getAvgResponse_getAvgWaiting_endTime0) 
{
    // P1: rel0 disp1 comp10 cpu6 - TA10 resp1 wait4
    // P2: rel2 disp5 comp22 cpu10 - TA20 resp3 wait10
    stats.recordRelease(1, 0); stats.recordFirstDispatch(1, 1); stats.recordTermination(1, 10, 6);
    stats.recordRelease(2, 2); stats.recordFirstDispatch(2, 5); stats.recordTermination(2, 22, 10);
    stats.setEndTime(22);
    EXPECT_DOUBLE_EQ(stats.getAvgTurnaround(), 15.0);
    EXPECT_DOUBLE_EQ(stats.getAvgResponse(),    2.0);
    EXPECT_DOUBLE_EQ(stats.getAvgWaiting(),     7.0);
}

TEST_F(StatisticsTest, getAvgTurnaround_getTerminatedCount_IncompleteProcessesExcluded) 
{
    stats.recordRelease(1, 0); stats.recordFirstDispatch(1, 1); stats.recordTermination(1, 10, 6);
    stats.recordRelease(2, 2); stats.recordFirstDispatch(2, 5);  // never terminated
    stats.setEndTime(22);
    EXPECT_DOUBLE_EQ(stats.getAvgTurnaround(), 10.0);  // only P1 counts
    EXPECT_EQ(stats.getTerminatedCount(), 1u);
}

TEST_F(StatisticsTest, getCpuUtilization) 
{
    stats.addBusyTime(30);
    stats.setEndTime(100);
    EXPECT_DOUBLE_EQ(stats.getCpuUtilization(), 30.0);  // 30 / (1*100) * 100
}

TEST_F(StatisticsTest, getResidencyRatio) 
{
    stats.recordResidentDispatch(); stats.recordResidentDispatch(); stats.recordResidentDispatch();
    stats.recordSwapIn();
    EXPECT_DOUBLE_EQ(stats.getResidencyRatio(), 75.0);  // 3 / (3+1) * 100
}

TEST_F(StatisticsTest, getPolicyEvictions_getEagerEvictions) 
{
    stats.recordPolicyEviction();
    stats.recordEagerEviction(); stats.recordEagerEviction();
    EXPECT_EQ(stats.getPolicyEvictions(), 1u);
    EXPECT_EQ(stats.getEagerEvictions(),  2u);
}

TEST_F(StatisticsTest, getCpuUtilization_getThroughput_endTime0) 
{
    EXPECT_DOUBLE_EQ(stats.getCpuUtilization(), 0.0);
    EXPECT_DOUBLE_EQ(stats.getThroughput(), 0.0);
}

TEST_F(StatisticsTest, report_ReportWritesValidJson) 
{
    stats.recordRelease(1, 0);
    stats.recordFirstDispatch(1, 2);
    stats.recordTermination(1, 20, 12);
    stats.setEndTime(20);

    stats.report("RR", "LRU");

    // read back the file report() wrote
    std::ifstream in("../output/stats.json");
    ASSERT_TRUE(in.is_open()) << "stats.json was not created";
    std::stringstream buf;
    buf << in.rdbuf();
    std::string json = buf.str();

    EXPECT_NE(json.find("\"algorithm\": \"RR\""), std::string::npos);
    EXPECT_NE(json.find("\"policy\": \"LRU\""), std::string::npos);
    EXPECT_NE(json.find("\"avgWaiting\": 8"), std::string::npos);
    EXPECT_NE(json.find("\"completed\": 1"), std::string::npos);
}