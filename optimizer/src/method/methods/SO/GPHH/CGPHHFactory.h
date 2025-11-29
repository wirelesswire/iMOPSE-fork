#pragma once

#include "../../../configMap/SConfigMap.h"
#include "../../../../problem/AProblem.h"
#include "../../../AMethod.h"
#include "operators/CGPHHInitialization.h"
#include "operators/CGPHHCrossover.h"
#include "operators/CGPHHMutation.h"

class CGPHHFactory {
public:
    static AMethod* CreateGPHH(
        SConfigMap* configMap,
        AProblem& problem
    );
    
    static void DeleteObjects();

private:
    static CGPHHInitialization* initialization;
    static CGPHHCrossover* crossover;
    static CGPHHMutation* mutation;
    
    static std::vector<std::string> Split(const std::string& s, char delimiter);
};
