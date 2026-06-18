#include "../inc/Logger.hpp"

void Logger::logEvent(unsigned long long time, std::string message)
{
    eventLog.push_back("[t=" + std::to_string(time) + "] " + message);
}

void Logger::logSnapshot(Snapshot s)
{
    snapshots.push_back(s);
}

void Logger::logProcessorSnapshot(ProcessorSnapshot s)
{
    processorSnapshots.push_back(s);
}

void Logger::exportText(std::string filename)
{
    std::ofstream outFile(filename);
    if (!outFile.is_open()) 
    {
        std::cout << "Error: Could not open file for writing: " << filename << std::endl;
        switch(errno)
        {
            case EACCES: std::cout << "Reason: Permission denied." << std::endl; break;
            case ENOENT: std::cout << "Reason: No such file or directory." << std::endl; break;
            case EISDIR: std::cout << "Reason: Is a directory." << std::endl; break;
            default:     std::cout << "Reason: Unknown error." << std::endl;
        }
        return;
    }
    for (const auto& event : eventLog) outFile << event << std::endl;
    outFile.close();
}

void Logger::exportJSON(std::string filename)
{
    std::ofstream outFile(filename);
    if (!outFile.is_open()) 
    {
        std::cout << "Error: Could not open file for writing: " << filename << std::endl;
        return;
    }

    outFile << "{\n";
    outFile << "  \"totalTime\": " << simEndTime << ",\n";
    outFile << "  \"snapshots\": [\n";
    for (size_t i = 0; i < snapshots.size(); ++i) 
    {
        const Snapshot& s = snapshots[i];
        outFile << "    {"
                << "\"time\": " << s.time << ", "
                << "\"processId\": " << s.processId << ", "
                << "\"state\": \"" << s.state << "\", "
                << "\"inRAM\": " << (s.inRAM ? "true" : "false") << ", "
                << "\"processorId\": " << s.processorId << "}";
        if (i < snapshots.size() - 1) outFile << ",";
        outFile << "\n";
    }

    outFile << "  ],\n";
    outFile << "  \"processorSnapshots\": [\n";
    for (size_t i = 0; i < processorSnapshots.size(); ++i)
    {
        const ProcessorSnapshot& s = processorSnapshots[i];
        outFile << "    {"
                << "\"time\": " << s.time << ", "
                << "\"processorId\": " << s.processorId << ", "
                << "\"state\": \"" << s.state << "\", "
                << "\"processId\": " << s.processId << "}";
        if (i < processorSnapshots.size() - 1) outFile << ",";
        outFile << "\n";
    }
    outFile << "  ]\n}";
    outFile.close();
}