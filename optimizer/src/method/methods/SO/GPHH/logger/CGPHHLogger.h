#pragma once
#include <vector>
#include <string>
#include "../../../../individual/SO/SSOIndividual.h"
#include "../../../../configMap/SConfigMap.h"

struct SGPHHLogConfig {
    bool EnableLogging = false;
    int LogInterval = 1;
    bool EnableGenerationReport = false;
    bool EnableFinalReport = false;
    
    bool LogGenerationTime = false;
    bool LogBestFitness = false;
    bool LogAvgFitness = false;
    bool LogWorstFitness = false;
    bool LogStdDevFitness = false;
    
    bool LogMedianFitness = false;
    bool LogVarianceFitness = false;
    bool LogP90Fitness = false;
    bool LogP95Fitness = false;
    
    bool LogBestDistance = false;
    bool LogBestFormula = false;
    bool LogBestSolution = false;
    bool LogPopulationDetails = false;
};

class CGPHHLogger {
public:
    static SGPHHLogConfig LoadConfig(SConfigMap* configMap);
    static void LogGeneration(int generation, const std::vector<SSOIndividual*>& population, const SGPHHLogConfig& config);
    static void LogFinalResult(const SSOIndividual* best, const SGPHHLogConfig& config);
    
private:
    static std::string GetHeader(const SGPHHLogConfig& config);
    static bool m_HeaderLogged;
};
