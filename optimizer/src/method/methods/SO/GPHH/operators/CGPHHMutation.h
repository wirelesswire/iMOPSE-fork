#pragma once

#include "../../../../operators/mutation/AMutation.h"
#include "../GPHHUtils.h"
#include "../CGPHHIndividual.h"

class CGPHHMutation : public AMutation {
public:
    CGPHHMutation(int maxDepth, const std::vector<std::string>& terminals, const std::vector<std::string>& functions);
    
    void Mutate(SProblemEncoding& problemEncoding, AIndividual &child) override;

private:
    int m_MaxDepth;
    std::vector<std::string> m_Terminals;
    std::vector<std::string> m_Functions;
};
