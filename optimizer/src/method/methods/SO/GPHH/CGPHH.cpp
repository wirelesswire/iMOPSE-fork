#include "CGPHH.h"
#include "../utils/aggregatedFitness/CAggregatedFitness.h"
#include "../utils/experiment/CSOExperimentUtils.h"
#include "../../../../utils/logger/ErrorUtils.h"
#include "nodes/terminals/CTerminals.h"
#include <iostream>
#include <chrono>
#include <algorithm>
#include <limits>
using std::cout;
using std::endl;

CGPHH::CGPHH(
	std::vector<float>& objectiveWeights,
	AProblem& evaluator,
	AInitialization& initialization,
	CFitnessTournament& fitnessTournament,
	ACrossover& crossover,
	AMutation& mutation,
	SConfigMap* configMap
) : ASOGeneticMethod(evaluator, initialization, crossover, mutation, objectiveWeights),
m_FitnessTournament(fitnessTournament)
{

	configMap->TakeValue("PopulationSize", m_PopulationSize);
	m_Population.reserve(m_PopulationSize);
	ErrorUtils::LowerThanZeroI("GPHH", "PopulationSize", m_PopulationSize);

	configMap->TakeValue("GenerationLimit", m_GenerationLimit);
	ErrorUtils::LowerThanZeroI("GPHH", "GenerationLimit", m_GenerationLimit);

	m_EliteSize = 0;
	configMap->TakeValue("EliteSize", m_EliteSize);
	if (m_EliteSize < 0) m_EliteSize = 0;
	if (m_EliteSize > m_PopulationSize) m_EliteSize = m_PopulationSize;

	m_LogConfig = CGPHHLogger::LoadConfig(configMap);

	m_CVRP = dynamic_cast<CCVRP*>(&evaluator);
	if (!m_CVRP) {
		throw std::runtime_error("GPHH currently only supports CVRP");
	}
}

void CGPHH::RunOptimization()
{
	cout << "Running GPHH" << endl;
	
	// Reset header flag for new run
	CGPHHLogger::ResetHeaderFlag();
	
	int generation = 0;

	for (size_t i = 0; i < m_PopulationSize; ++i)
	{
		CreateIndividual();
	}

	// Get optimal value from CVRP template
	float optimalValue = m_CVRP->GetCVRPTemplate().GetOptimalValue();

	// Initial generation logging
	CGPHHLogger::LogGeneration(generation, m_Population, m_LogConfig, 0, optimalValue);

	while (generation < m_GenerationLimit)
	{
		auto start = std::chrono::high_resolution_clock::now();
		EvolveToNextGeneration();
		auto end = std::chrono::high_resolution_clock::now();
		long long duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

		CGPHHLogger::LogGeneration(generation, m_Population, m_LogConfig, duration, optimalValue);
		generation++;
	}

	auto* best = CSOExperimentUtils::FindBest(m_Population);
	cout << "Best individual: " << best->m_Fitness << endl;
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
	//  Store elite individuals 
	std::vector<CGPHHIndividual*> elites;
	if (m_EliteSize > 0) {
		// Sort population by fitness
		std::vector<SSOIndividual*> sortedPop = m_Population;
		std::sort(sortedPop.begin(), sortedPop.end(),
			[](SSOIndividual* a, SSOIndividual* b) {
				return a->m_Fitness < b->m_Fitness;
			});

		// Copy elite individuals
		for (int i = 0; i < m_EliteSize && i < sortedPop.size(); ++i) {
			elites.push_back(new CGPHHIndividual(*static_cast<CGPHHIndividual*>(sortedPop[i])));
		}
	}

	std::vector<SSOIndividual*> children;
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

	if (m_EliteSize > 0 && !elites.empty()) {
		// Sort children by fitness (worst first)
		std::sort(children.begin(), children.end(),
			[](SSOIndividual* a, SSOIndividual* b) {
				return a->m_Fitness > b->m_Fitness;
			});

		// Replace worst  with elites
		for (size_t i = 0; i < elites.size() && i < children.size(); ++i) {
			delete children[i];
			children[i] = elites[i];
		}
	}

	for (auto& i : m_Population)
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



	// Flatten tree 
	ind.FlattenTree();

	// Build list of customer indices (exclude depots)
	std::vector<int> unvisited;
	unvisited.reserve(cities.size());

	for (size_t i = 0; i < cities.size(); ++i) {
		bool isDepot = false;
		for (size_t d : depots) {
			if (cities[i].m_ID == d) {
				isDepot = true;
				break;
			}
		}
		if (!isDepot) {
			unvisited.push_back(i);
		}
	}



	const int customerCount = unvisited.size();

	ind.m_Genotype.m_IntGenotype.clear();
	ind.m_Genotype.m_IntGenotype.reserve(customerCount);

	// Find first depot
	int currentLoc = -1;
	size_t firstDepotId = depots[0];
	for (size_t i = 0; i < cities.size(); ++i) {
		if (cities[i].m_ID == firstDepotId) {
			currentLoc = i;
			break;
		}
	}


	float currentLoad = 0;
	float totalDistance = 0;

	std::vector<bool> isUnvisited(cities.size(), false);
	for (int idx : unvisited) {
		isUnvisited[idx] = true;
	}

	// Pre-allocate NCC cache and nearest neighbor pointers - OPTIMIZATION
	std::vector<float> nccCache(cities.size(), 0.0f);
	std::vector<size_t> nccPointer(cities.size(), 0); // Track position in nearest neighbor list
	
	// Initialize NCC for all customers
	for (int idx : unvisited) {
		const auto& nearestNeighbors = templateData.GetNearestNeighborsCache(idx);
		for (size_t i = 0; i < nearestNeighbors.size(); ++i) {
			size_t neighborIdx = nearestNeighbors[i];
			if (isUnvisited[neighborIdx]) {
				nccCache[idx] = distMtx[idx][neighborIdx];
				nccPointer[idx] = i;
				break;
			}
		}
	}

	while (!unvisited.empty()) {


		// Candidates are all unvisited cities
		const std::vector<int>& candidates = unvisited;

		int bestCandidate = candidates[0];
		float bestScore = -std::numeric_limits<float>::max();

		// Evaluate all candidates 
		for (size_t i = 0; i < candidates.size(); ++i) {
			int candidate = candidates[i];

			SGPHHContext context;
			context.distanceToCandidate = distMtx[currentLoc][candidate];
			context.candidateDemand = cities[candidate].m_demand;
			context.remainingCapacity = capacity - currentLoad;
			context.distToNextClosest = nccCache[candidate]; // Use pre-cached NCC

			// Use iterative evaluation instead of recursive (OPTIMIZATION)
			float score = ind.EvaluateIterative(context);

			if (score > bestScore) {
				bestScore = score;
				bestCandidate = candidate;
			}
		}

		
		// Move to best candidate
		// Check capacity
		if (currentLoad + cities[bestCandidate].m_demand > capacity) {
			// Go to depot first 
			size_t nearestDepot = templateData.GetCachedNearestDepotIdx(currentLoc);
			float distToDepot = distMtx[currentLoc][nearestDepot];
			float distFromDepot = distMtx[nearestDepot][bestCandidate];
			
			totalDistance += distToDepot;
			currentLoad = 0;
			currentLoc = nearestDepot;

			// Now move from depot to candidate
			totalDistance += distFromDepot;
			currentLoad += cities[bestCandidate].m_demand;
			currentLoc = bestCandidate;
		}
		else {
			float dist = distMtx[currentLoc][bestCandidate];
			totalDistance += dist;
			currentLoad += cities[bestCandidate].m_demand;
			currentLoc = bestCandidate;
		}

		// Remove bestCandidate from unvisited list and update lookup array
		isUnvisited[bestCandidate] = false;
		for (auto it = unvisited.begin(); it != unvisited.end(); ++it) {
			if (*it == bestCandidate) {
				unvisited.erase(it);
				break;
			}
		}

		// Update NCC cache for remaining unvisited customers - only advance pointers if needed
		for (int idx : unvisited) {
			const auto& nearestNeighbors = templateData.GetNearestNeighborsCache(idx);
			size_t& ptr = nccPointer[idx];
			
			// If current nearest neighbor is still unvisited, no update needed
			if (ptr < nearestNeighbors.size() && isUnvisited[nearestNeighbors[ptr]]) {
				continue;
			}
			
			// Find next unvisited neighbor
			nccCache[idx] = 0.0f;
			for (size_t i = ptr + 1; i < nearestNeighbors.size(); ++i) {
				size_t neighborIdx = nearestNeighbors[i];
				if (isUnvisited[neighborIdx]) {
					nccCache[idx] = distMtx[idx][neighborIdx];
					nccPointer[idx] = i;
					break;
				}
			}
		}

		ind.m_Genotype.m_IntGenotype.push_back(bestCandidate);
	}

	// Return to depot 
	size_t nearestDepot = templateData.GetCachedNearestDepotIdx(currentLoc);
	totalDistance += distMtx[currentLoc][nearestDepot];

	ind.m_Evaluation[0] = totalDistance;
	ind.m_NormalizedEvaluation[0] = totalDistance;
}
