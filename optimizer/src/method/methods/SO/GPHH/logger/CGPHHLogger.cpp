#include "CGPHHLogger.h"
#include "../CGPHHIndividual.h"
#include "../../../../../utils/logger/CExperimentLogger.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iostream>
#include <numeric>

bool CGPHHLogger::m_HeaderLogged = false;

SGPHHLogConfig CGPHHLogger::LoadConfig(SConfigMap* configMap) {
    SGPHHLogConfig config;
    int val;
    
    if (configMap->TakeValue("EnableLogging", val)) config.EnableLogging = (val != 0);
    if (configMap->TakeValue("EnableConsoleOutput", val)) config.EnableConsoleOutput = (val != 0);
    if (configMap->TakeValue("LogInterval", val)) config.LogInterval = val;
    if (configMap->TakeValue("EnableGenerationReport", val)) config.EnableGenerationReport = (val != 0);
    if (configMap->TakeValue("EnableFinalReport", val)) config.EnableFinalReport = (val != 0);
    
    if (configMap->TakeValue("LogGenerationTime", val)) config.LogGenerationTime = (val != 0);
    if (configMap->TakeValue("LogBestFitness", val)) config.LogBestFitness = (val != 0);
    if (configMap->TakeValue("LogAvgFitness", val)) config.LogAvgFitness = (val != 0);
    if (configMap->TakeValue("LogWorstFitness", val)) config.LogWorstFitness = (val != 0);
    if (configMap->TakeValue("LogStdDevFitness", val)) config.LogStdDevFitness = (val != 0);
    
    if (configMap->TakeValue("LogMedianFitness", val)) config.LogMedianFitness = (val != 0);
    if (configMap->TakeValue("LogVarianceFitness", val)) config.LogVarianceFitness = (val != 0);
    if (configMap->TakeValue("LogP90Fitness", val)) config.LogP90Fitness = (val != 0);
    if (configMap->TakeValue("LogP95Fitness", val)) config.LogP95Fitness = (val != 0);
    
    if (configMap->TakeValue("LogBestDistance", val)) config.LogBestDistance = (val != 0);
    if (configMap->TakeValue("LogBestFormula", val)) config.LogBestFormula = (val != 0);
    if (configMap->TakeValue("LogBestSolution", val)) config.LogBestSolution = (val != 0);
    if (configMap->TakeValue("LogPopulationDetails", val)) config.LogPopulationDetails = (val != 0);
    if (configMap->TakeValue("LogOptimalValue", val)) config.LogOptimalValue = (val != 0);
    
    return config;
}

std::string CGPHHLogger::GetHeader(const SGPHHLogConfig& config) {
    std::stringstream ss;
    ss << "Generation";
    if (config.LogGenerationTime) ss << ";Time(ms)";
    if (config.LogBestFitness) ss << ";BestFitness";
    if (config.LogAvgFitness) ss << ";AvgFitness";
    if (config.LogWorstFitness) ss << ";WorstFitness";
    if (config.LogStdDevFitness) ss << ";StdDevFitness";
    if (config.LogMedianFitness) ss << ";MedianFitness";
    if (config.LogVarianceFitness) ss << ";VarianceFitness";
    if (config.LogP90Fitness) ss << ";P90Fitness";
    if (config.LogP95Fitness) ss << ";P95Fitness";
    if (config.LogBestDistance) ss << ";BestDistance";
    if (config.LogOptimalValue) ss << ";OptimalValue";
    if (config.LogBestFormula) ss << ";BestFormula";
    if (config.LogBestSolution) ss << ";BestSolution";
    return ss.str();
}

void CGPHHLogger::LogGeneration(int generation, const std::vector<SSOIndividual*>& population, const SGPHHLogConfig& config, long long durationMs) {
    LogGeneration(generation, population, config, durationMs, 0.0f);
}

void CGPHHLogger::LogGeneration(int generation, const std::vector<SSOIndividual*>& population, const SGPHHLogConfig& config, long long durationMs, float optimalValue) {
    if (!config.EnableLogging) return;
    if (generation % config.LogInterval != 0) return;
    
    if (!m_HeaderLogged && config.EnableGenerationReport) {
        CExperimentLogger::AddLine(GetHeader(config).c_str());
        m_HeaderLogged = true;
    }
    
    // Calculate stats
    std::vector<float> fitnesses;
    fitnesses.reserve(population.size());
    for (auto* ind : population) {
        fitnesses.push_back(ind->m_Fitness);
    }
    
    std::sort(fitnesses.begin(), fitnesses.end());
    
    float bestFitness = fitnesses.front();
    float worstFitness = fitnesses.back();
    float sumFitness = std::accumulate(fitnesses.begin(), fitnesses.end(), 0.0f);
    float avgFitness = sumFitness / fitnesses.size();
    
    float variance = 0.0f;
    for (float f : fitnesses) {
        variance += (f - avgFitness) * (f - avgFitness);
    }
    variance /= fitnesses.size();
    float stdDev = std::sqrt(variance);
    
    float median = fitnesses[fitnesses.size() / 2];
    float p90 = fitnesses[static_cast<size_t>(fitnesses.size() * 0.9)];
    float p95 = fitnesses[static_cast<size_t>(fitnesses.size() * 0.95)];
    
    // Find best individual
    auto it = std::min_element(population.begin(), population.end(), [](SSOIndividual* a, SSOIndividual* b){
        return a->m_Fitness < b->m_Fitness;
    });
    CGPHHIndividual* bestInd = static_cast<CGPHHIndividual*>(*it);
 
    // Console output
    if (config.EnableConsoleOutput) {
        std::cout << "Gen " << generation << ": Best=" << bestFitness << " Avg=" << avgFitness << " Time=" << durationMs << "ms";
        if (config.LogOptimalValue && optimalValue > 0.0f) {
            std::cout << " Optimal=" << optimalValue;
         }
   if (config.LogBestFormula && bestInd->m_Root) {
 std::cout << " Formula=" << bestInd->m_Root->ToString();
        }
        std::cout << std::endl;
    }
    
    // CSV output
    if (config.EnableGenerationReport) {
    std::stringstream ss;
        ss << generation;
        
        if (config.LogGenerationTime) ss << ";" << durationMs;
        if (config.LogBestFitness) ss << ";" << bestFitness;
        if (config.LogAvgFitness) ss << ";" << avgFitness;
     if (config.LogWorstFitness) ss << ";" << worstFitness;
        if (config.LogStdDevFitness) ss << ";" << stdDev;
        if (config.LogMedianFitness) ss << ";" << median;
        if (config.LogVarianceFitness) ss << ";" << variance;
        if (config.LogP90Fitness) ss << ";" << p90;
    if (config.LogP95Fitness) ss << ";" << p95;
        
        if (config.LogBestDistance) ss << ";" << bestInd->m_Evaluation[0];
  if (config.LogOptimalValue) ss << ";" << optimalValue;
    if (config.LogBestFormula) ss << ";" << (bestInd->m_Root ? bestInd->m_Root->ToString() : "null");
   if (config.LogBestSolution) {
            ss << ";";
  for (size_t i = 0; i < bestInd->m_Genotype.m_IntGenotype.size(); ++i) {
        ss << bestInd->m_Genotype.m_IntGenotype[i] << (i < bestInd->m_Genotype.m_IntGenotype.size() - 1 ? " " : "");
            }
        }
        
    CExperimentLogger::AddLine(ss.str().c_str());
    }
}

void CGPHHLogger::LogFinalResult(const SSOIndividual* best, const SGPHHLogConfig& config) {
    if (!config.EnableFinalReport) return;
    
    if (config.EnableConsoleOutput) {
        std::cout << "\n=== Final Report ===\n";
        std::cout << "Best Fitness: " << best->m_Fitness << "\n";
        
        const CGPHHIndividual* bestInd = static_cast<const CGPHHIndividual*>(best);
        if (bestInd->m_Root) {
            std::cout << "Best Formula: " << bestInd->m_Root->ToString() << "\n";
        }
        
        std::cout << "Best Solution: ";
        for (int val : bestInd->m_Genotype.m_IntGenotype) {
            std::cout << val << " ";
        }
        std::cout << "\n";
    }
}

void CGPHHLogger::ResetHeaderFlag() {
    m_HeaderLogged = false;
}
