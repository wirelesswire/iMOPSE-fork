#include "CGPHH.h"
#include "../utils/aggregatedFitness/CAggregatedFitness.h"
#include "../utils/experiment/CSOExperimentUtils.h"
#include "../../../../utils/logger/ErrorUtils.h"
#include "nodes/terminals/CTerminals.h"
#include <iostream>
#include <chrono>
using std::cout;
using std::endl;
CGPHH::CGPHH(
        std::vector<float> &objectiveWeights,
        AProblem &evaluator,
        AInitialization &initialization,
        CFitnessTournament &fitnessTournament,
        ACrossover &crossover,
        AMutation &mutation,
        SConfigMap *configMap
) : ASOGeneticMethod(evaluator, initialization, crossover, mutation, objectiveWeights),
    m_FitnessTournament(fitnessTournament)
{
    
    configMap->TakeValue("PopulationSize", m_PopulationSize);
    m_Population.reserve(m_PopulationSize);
    ErrorUtils::LowerThanZeroI("GPHH", "PopulationSize", m_PopulationSize);

    configMap->TakeValue("GenerationLimit", m_GenerationLimit);
    ErrorUtils::LowerThanZeroI("GPHH", "GenerationLimit", m_GenerationLimit);
    
    m_LogConfig = CGPHHLogger::LoadConfig(configMap);
    
    m_CVRP = dynamic_cast<CCVRP*>(&evaluator);
    if (!m_CVRP) {
        throw std::runtime_error("GPHH currently only supports CVRP");
    }
}

void CGPHH::RunOptimization()
{
    cout << "Running GPHH" << endl;
    int generation = 0;

    for (size_t i = 0; i < m_PopulationSize; ++i)
    {
        CreateIndividual();
    }
    
    
    // Initial generation logging
    CGPHHLogger::LogGeneration(generation, m_Population, m_LogConfig, 0);

    while (generation < m_GenerationLimit)
    {
        auto start = std::chrono::high_resolution_clock::now();
        EvolveToNextGeneration();
        auto end = std::chrono::high_resolution_clock::now();
        long long duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        
        CGPHHLogger::LogGeneration(generation, m_Population, m_LogConfig, duration);
        generation++;
    }

    auto* best = CSOExperimentUtils::FindBest(m_Population);
    cout<< "Best individual: " << best->m_Fitness << endl;
    CGPHHLogger::LogFinalResult(best, m_LogConfig);
    CSOExperimentUtils::LogResultData(*best, m_Problem);
}

void CGPHH::CreateIndividual()
{
    SProblemEncoding& problemEncoding = m_Problem.GetProblemEncoding();
    auto* newInd = static_cast<CGPHHIndividual*>(m_Initialization.CreateSOIndividual(problemEncoding));

    Evaluate(*newInd);
    CAggregatedFitness::CountFitness(*newInd, m_ObjectiveWeights);

    m_Population.push_back(newInd);
}

void CGPHH::EvolveToNextGeneration()
{
    std::vector<SSOIndividual *> children;
    children.reserve(m_PopulationSize);

    for (size_t i = 0; i < m_PopulationSize; i += 2)
    {
        auto* firstParent = m_FitnessTournament.Select(m_Population);
        auto* secondParent = m_FitnessTournament.Select(m_Population);

        auto* firstChild = new CGPHHIndividual(*static_cast<CGPHHIndividual*>(firstParent));
        auto* secondChild = new CGPHHIndividual(*static_cast<CGPHHIndividual*>(secondParent));

        m_Crossover.Crossover(
                m_Problem.GetProblemEncoding(),
                *firstParent,
                *secondParent,
                *firstChild,
                *secondChild
        );

        m_Mutation.Mutate(m_Problem.GetProblemEncoding(), *firstChild);
        m_Mutation.Mutate(m_Problem.GetProblemEncoding(), *secondChild);

        Evaluate(*firstChild);
        CAggregatedFitness::CountFitness(*firstChild, m_ObjectiveWeights);
        Evaluate(*secondChild);
        CAggregatedFitness::CountFitness(*secondChild, m_ObjectiveWeights);

        children.emplace_back(firstChild);
        children.emplace_back(secondChild);
    }

    for (auto& i: m_Population)
    {
        delete i;
    }

    m_Population.clear();
    m_Population.swap(children);
}

void CGPHH::Evaluate(CGPHHIndividual& ind) {

    CCVRPTemplate& templateData = m_CVRP->GetCVRPTemplate();
    const auto& cities = templateData.GetCities();
    const auto& distMtx = templateData.GetDistMtx();
    const auto& depots = templateData.GetDepots();
    int capacity = templateData.GetCapacity();
    
    std::vector<bool> visited(cities.size(), false);
    int visitedCount = 0;
    
    ind.m_Genotype.m_IntGenotype.clear();
    ind.m_Genotype.m_IntGenotype.reserve(cities.size());
    
    
    // Count customers and mark depots as visited
    int customerCount = 0;
    for (size_t i = 0; i < cities.size(); ++i) {
        bool isDepot = false;
        for (size_t d : depots) {
            if (cities[i].m_ID == d) {
                isDepot = true;
                visited[i] = true; // Mark depot as visited but don't increment visitedCount
                break;
            }
        }
        if (!isDepot) customerCount++;
    }
    
    int currentLoc = -1;
    size_t firstDepotId = depots[0];
    for(size_t i=0; i<cities.size(); ++i) {
        if(cities[i].m_ID == firstDepotId) {
            currentLoc = i;
            break;
        }
    }
    float currentLoad = 0;
    float totalDistance = 0;
    
    while (visitedCount < customerCount) {
        // Find candidates (only unvisited cities)
        std::vector<int> candidates;
        for (size_t i = 0; i < cities.size(); ++i) {
            if (!visited[i]) {
                candidates.push_back(i);
            }
        }
        
        if (candidates.empty()) break;
        
        
        int bestCandidate = candidates[0]; // FIX: Use first candidate from list, not index 0

        SGPHHContext context;
        context.distanceToCandidate = distMtx[currentLoc][candidates[0]];
        context.candidateDemand = cities[candidates[0]].m_demand;
        context.remainingCapacity = capacity - currentLoad;

        float bestScore = ind.m_Root->Evaluate(context); 

        for (size_t i = 1; i < candidates.size(); ++i) { // FIX: Changed int to size_t
            int candidate = candidates[i];  

            SGPHHContext context;
            context.distanceToCandidate = distMtx[currentLoc][candidate];
            context.candidateDemand = cities[candidate].m_demand;
            context.remainingCapacity = capacity - currentLoad;
            
            // Calculate NCC (Next Closest Customer)
            float minNextDist = 1e9;
            for (int other : candidates) {
                if (other != candidate) {
                    float d = distMtx[candidate][other];
                    if (d < minNextDist) minNextDist = d;
                }
            }
            if (minNextDist > 1e8) minNextDist = 0;
            context.distToNextClosest = minNextDist;
            
            float score = ind.m_Root->Evaluate(context);

            if (score > bestScore) {
                bestScore = score;
                bestCandidate = candidate;
            }
        }
        
        // Move to best candidate
        // Check capacity
        if (currentLoad + cities[bestCandidate].m_demand > capacity) {
            // Go to depot first
            size_t nearestDepot = m_CVRP->GetNearestDepotIdx(currentLoc);
            totalDistance += distMtx[currentLoc][nearestDepot];
            currentLoad = 0;
            currentLoc = nearestDepot;
            
            // Now move from depot to candidate
            totalDistance += distMtx[currentLoc][bestCandidate];
            currentLoad += cities[bestCandidate].m_demand;
            currentLoc = bestCandidate;
        } else {
            totalDistance += distMtx[currentLoc][bestCandidate];
            currentLoad += cities[bestCandidate].m_demand;
            currentLoc = bestCandidate;
        }
        
        visited[bestCandidate] = true;
        visitedCount++; // This is correct - increment after marking visited
        ind.m_Genotype.m_IntGenotype.push_back(bestCandidate);
    }
    
    // Return to depot
    size_t nearestDepot = m_CVRP->GetNearestDepotIdx(currentLoc);
    totalDistance += distMtx[currentLoc][nearestDepot];
    
    if(totalDistance < 1000) {
        totalDistance = 1e9; // Penalize invalid solutions
    }
    ind.m_Evaluation[0] = totalDistance;
    ind.m_NormalizedEvaluation[0] = totalDistance; 
}
