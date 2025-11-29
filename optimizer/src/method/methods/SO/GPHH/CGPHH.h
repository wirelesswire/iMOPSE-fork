#pragma once

#include "../ASOGeneticMethod.h"
#include "CGPHHIndividual.h"
#include "../../../../problem/problems/CVRP/CCVRP.h"
#include "../../../operators/selection/selections/CFitnessTournament.h"
#include "../../../configMap/SConfigMap.h"
#include "logger/CGPHHLogger.h"

class CGPHH : public ASOGeneticMethod {
public:
    CGPHH(
        std::vector<float> &objectiveWeights,
        AProblem &evaluator,
        AInitialization &initialization,
        CFitnessTournament &fitnessTournament,
        ACrossover &crossover,
        AMutation &mutation,
        SConfigMap *configMap
    );
    
    void RunOptimization() override;

private:
    void CreateIndividual();
    void EvolveToNextGeneration();
    
    // The core GPHH evaluation (simulation)
    void Evaluate(CGPHHIndividual& ind);
    
    CFitnessTournament& m_FitnessTournament;
    int m_PopulationSize;
    int m_GenerationLimit;
    
    // Cache for CVRP data to avoid repeated lookups
    // Cache for CVRP data to avoid repeated lookups
    CCVRP* m_CVRP;
    
    SGPHHLogConfig m_LogConfig;
};
