#pragma once

#include <string>
#include <vector>
#include <fstream>
#include "Process.hpp"
#include "SimulationParams.hpp"

class Parser
{
public:
    static void parse(const std::string& filename, 
                      SimulationParams& params, 
                      std::vector<Process>& processes);

private:
    static void parseProcess(std::ifstream& fin, 
                             std::vector<Process>& processes);
    
    static void parseSequence(const std::string& line,
                              std::vector<unsigned int>& execution,
                              std::vector<unsigned int>& syscalls);
};