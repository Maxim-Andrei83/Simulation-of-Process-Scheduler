#include "LoggerMock.hpp"
#include <memory>

extern std::unique_ptr<LoggerMock> g_loggerMock;

void Logger::logEvent(unsigned long long time, std::string message) 
{
    if (g_loggerMock) 
    {
        g_loggerMock->logEvent_mock(time, message);
    }
}
void Logger::exportText(std::string filename) 
{
    if (g_loggerMock) 
    {
        g_loggerMock->exportText_mock(filename);
    }
}
void Logger::exportJSON(std::string filename)
{
    if (g_loggerMock)
    {
        g_loggerMock->exportJSON_mock(filename);
    }
}
void Logger::logSnapshot(Snapshot snap) 
{
    if(g_loggerMock)
    {
        g_loggerMock->logSnapshot_mock(snap);
    }
}

void Logger::logProcessorSnapshot(ProcessorSnapshot snap)
{
    if(g_loggerMock)
    {
        g_loggerMock->logProcessorSnapshot_mock(snap);
    }
}