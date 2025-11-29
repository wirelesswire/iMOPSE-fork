#pragma once

#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

struct SGPHHContext {
    float distanceToCandidate;
    float candidateDemand;
    float remainingCapacity;
    float distToNextClosest; // ncc
    // Add more if needed
};

class AGPHHNode {
public:
    virtual ~AGPHHNode() = default;

    virtual float Evaluate(const SGPHHContext& context) = 0;
    virtual AGPHHNode* Clone() = 0;
    
    // For debugging/logging
    virtual std::string ToString() = 0;
};
