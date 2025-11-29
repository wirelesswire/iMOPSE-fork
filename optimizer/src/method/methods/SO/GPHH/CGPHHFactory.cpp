#include "CGPHHFactory.h"
#include "CGPHH.h"
#include "../../../operators/selection/selections/CFitnessTournament.h"
#include <sstream>

CGPHHInitialization* CGPHHFactory::initialization = nullptr;
CGPHHCrossover* CGPHHFactory::crossover = nullptr;
CGPHHMutation* CGPHHFactory::mutation = nullptr;

AMethod* CGPHHFactory::CreateGPHH(SConfigMap* configMap, AProblem& problem) {
    
    int treeDepthLimit = 5;
    configMap->TakeValue("TreeDepthLimit", treeDepthLimit);
    
    std::string heuristicsStr;
    std::vector<std::string> terminals;
    if (configMap->TakeValue("EnabledHeuristics", heuristicsStr)) {
        terminals = Split(heuristicsStr, ',');
    } else {
        // Default terminals
        terminals = {"Dist", "Demand", "RC", "DRC", "NCC", "Const"};
    }
    
    std::string operatorsStr;
    std::vector<std::string> functions;
    if (configMap->TakeValue("EnabledOperators", operatorsStr)) {
        functions = Split(operatorsStr, ',');
    } else {
        // Default functions
        functions = {"+", "-", "*", "/", "min", "max"};
    }
    
    initialization = new CGPHHInitialization(treeDepthLimit, terminals, functions);
    crossover = new CGPHHCrossover(treeDepthLimit);
    mutation = new CGPHHMutation(treeDepthLimit, terminals, functions);
    
    // Create Fitness Tournament (standard)
    // Usually factory creates it or passes it. 
    // CGAFactory creates it locally?
    // Let's check CGAFactory. 
    // But here we can just create it.
    // Wait, CGA takes CFitnessTournament&.
    // We need to manage its lifecycle.
    // Let's create it here and delete it in DeleteObjects, or make it a member of CGPHH?
    // CGPHH takes CFitnessTournament&.
    // So we need to create it.
    
    // Actually, CGAFactory creates it and passes it.
    // Let's assume we need to store it statically too.
    
    static CFitnessTournament* tournament = nullptr;
    if (tournament) delete tournament;
    
    int tournamentSize = 2;
    configMap->TakeValue("TournamentSize", tournamentSize);
    tournament = new CFitnessTournament(tournamentSize);
    
    // Objective weights (SO = 1 weight usually 1.0)
    static std::vector<float> weights = {1.0f};
    
    return new CGPHH(
        weights,
        problem,
        *initialization,
        *tournament,
        *crossover,
        *mutation,
        configMap
    );
}

void CGPHHFactory::DeleteObjects() {
    if (initialization) { delete initialization; initialization = nullptr; }
    if (crossover) { delete crossover; crossover = nullptr; }
    if (mutation) { delete mutation; mutation = nullptr; }
    // tournament?
}

std::vector<std::string> CGPHHFactory::Split(const std::string& s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delimiter)) {
        // Trim whitespace?
        // Simple trim
        size_t first = token.find_first_not_of(' ');
        if (std::string::npos == first) {
            continue;
        }
        size_t last = token.find_last_not_of(' ');
        tokens.push_back(token.substr(first, (last - first + 1)));
    }
    return tokens;
}
