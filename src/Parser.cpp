#include "../inc/Parser.hpp"
#include <iostream>
#include <sstream>

void Parser::parse(const std::string& filename, 
                   SimulationParams& params, 
                   std::vector<Process>& processes)
{
    std::ifstream fin(filename);
    if(!fin.is_open()) {
        std::cout << "Error: Could not open file: " << filename << std::endl;
        return;
    }

    std::string token;
    while(fin >> token) {
        if(token == "processors")       fin >> params.noCPUs;
        else if(token == "memory")      fin >> params.ramSize;
        else if(token == "sys_period")  fin >> params.systemRelease;
        else if(token == "disk_rate")   fin >> params.diskTransferRate;
        else if(token == "quantum")     fin >> params.timeSlice;
        else if(token == "algorithm")   fin >> params.schedulingAlgorithm;
        else if(token == "process")     parseProcess(fin, processes);
        else if(token == "memory_policy") fin >> params.replacementPolicy;
        else if(token == "min_residency")  fin >> params.minResidencyTime;
        else if(token == "min_run_time")   fin >> params.minRunTime;
        else if(token == "aging_delta")    fin >> params.agingDelta;
        else if(token == "aging_interval") fin >> params.agingInterval;
        else if(token == "eager_eviction") fin >> params.eagerEviction;
        else continue;
    }
}

void Parser::parseProcess(std::ifstream& fin, 
                           std::vector<Process>& processes)
{
    unsigned int release = 0;
    unsigned int memory = 0;
    unsigned int priority = 0;
    std::vector<unsigned int> execution;
    std::vector<unsigned int> syscalls;

    std::string token;
    while(fin >> token) {
        if(token == "release")        fin >> release;
        else if(token == "memory")    fin >> memory;
        else if(token == "priority")  fin >> priority;
        else if(token == "sequence") 
        {
            // read rest of line for sequence
            std::string line;
            std::getline(fin, line);
            parseSequence(line, execution, syscalls);

            unsigned int id = processes.size() + 1;
            processes.push_back(Process(id, release, memory, 
                                       execution, syscalls, priority));
        }
        else continue;
    }
}

void Parser::parseSequence(const std::string& line,
                            std::vector<unsigned int>& execution,
                            std::vector<unsigned int>& syscalls)
{
    execution.clear();
    syscalls.clear();
    // find content between parentheses
    size_t start = line.find('(');
    size_t end = line.find(')');
    
    if(start == std::string::npos || end == std::string::npos) return;
    
    std::string sequence = line.substr(start + 1, end - start - 1);
    std::istringstream ss(sequence);
    
    unsigned int num;
    unsigned int index = 0;
    while(ss >> num) {
        if(index % 2 == 0)
            execution.push_back(num);
        else
            syscalls.push_back(num);
        index++;
    }
}