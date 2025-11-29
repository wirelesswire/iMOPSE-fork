#pragma once

#include "../../../individual/SO/SSOIndividual.h"
#include "nodes/AGPHHNode.h"

class CGPHHIndividual : public SSOIndividual {
public:
    CGPHHIndividual();
    CGPHHIndividual(const CGPHHIndividual& other);
    ~CGPHHIndividual() override;

    AGPHHNode* m_Root;

    // Helper to clear tree
    void Clear();
};
