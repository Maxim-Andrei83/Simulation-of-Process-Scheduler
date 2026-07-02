#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>
#include "../inc/Process.hpp"
#include "../inc/Simulation.hpp"
#include "../inc/SimulationParams.hpp"
#include "../inc/Parser.hpp"
#include "../inc/Logger.hpp"
#include "../inc/AlgorithmFactory.hpp"
#include "../inc/ReplacementPolicyFactory.hpp"
#include "../inc/Statistics.hpp"

using namespace std;

int main(int argc, char* argv[])
{
    SimulationParams params;
    vector<Process> processes;
    if(argc < 3) 
    {
        cout << "Usage: scheduler <input_file> <log_file> [suffix]" << endl;
        return 1;
    }

    std::string suffix = (argc >= 4) ? argv[3] : "lru"; 
    
    Parser::parse(argv[1], params, processes);
    
    // 2. create logger and algorithm
    Logger* logger = new Logger();

    SchedulingAlgorithm* algorithm = AlgorithmFactory::create(params);
    ReplacementPolicy* policy = ReplacementPolicyFactory::createPolicy(params);

    if(algorithm->usesQuantum() == true && params.timeSlice == 0)
    {
        std::cout << "Error: quantum required for Round Robin" << std::endl;
        return 1;
    }

    if(algorithm->supportsAging() == true && (params.agingDelta == 0 || params.agingInterval == 0))
    {
        cout << "Error: agingDelta or agingInterval cannot be less than 1";
        return 1;
    }

    // 3. create and run simulation
    Statistics stats(params.noCPUs);
    Simulation sim(params, std::move(processes), algorithm, logger, policy, stats);
    sim.run();
    
    // 4. output results
    logger->exportText(argv[2]);
    stats.report(params.schedulingAlgorithm, policy->getName(),
             "../output/stats_" + suffix + ".json");
    logger->exportJSON("../output/simulation_" + suffix + ".json");

    delete logger;
    delete algorithm;
    delete policy;

    std::cout << "DONE" << std::endl;
    
    return 0;
}