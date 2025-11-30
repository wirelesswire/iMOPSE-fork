#pragma once

#include "../AGPHHNode.h"
#include <string>
#include <sstream>

// Distance to the customer being considered
class CDist : public AGPHHNode {
public:
    float Evaluate(const SGPHHContext& context) override {
        return context.distanceToCandidate;
    }
    AGPHHNode* Clone() override { return new CDist(); }
    std::string ToString() override { return "Dist"; }
    EGPHHNodeType GetNodeType() const override { return EGPHHNodeType::Terminal; }
    bool IsTerminal() const override { return true; }
};

// Customer demand
class CDemand : public AGPHHNode {
public:
    float Evaluate(const SGPHHContext& context) override {
        return context.candidateDemand;
    }
    AGPHHNode* Clone() override { return new CDemand(); }
    std::string ToString() override { return "Demand"; }
    EGPHHNodeType GetNodeType() const override { return EGPHHNodeType::Terminal; }
    bool IsTerminal() const override { return true; }
};

// Vehicle remaining capacity
class CRemCapacity : public AGPHHNode {
public:
    float Evaluate(const SGPHHContext& context) override {
        return context.remainingCapacity;
    }
    AGPHHNode* Clone() override { return new CRemCapacity(); }
    std::string ToString() override { return "RC"; }
    EGPHHNodeType GetNodeType() const override { return EGPHHNodeType::Terminal; }
    bool IsTerminal() const override { return true; }
};

// Ratio of demand to remaining capacity
class CDemandRemCapRatio : public AGPHHNode {
public:
    float Evaluate(const SGPHHContext& context) override {
        if (context.remainingCapacity == 0) return 1e9; // Protect against div by zero
        return context.candidateDemand / context.remainingCapacity;
    }
    AGPHHNode* Clone() override { return new CDemandRemCapRatio(); }
    std::string ToString() override { return "DRC"; }
    EGPHHNodeType GetNodeType() const override { return EGPHHNodeType::Terminal; }
    bool IsTerminal() const override { return true; }
};

// Next closest customer
class CNextClosest : public AGPHHNode {
public:
    float Evaluate(const SGPHHContext& context) override {
        return context.distToNextClosest;
    }
    AGPHHNode* Clone() override { return new CNextClosest(); }
    std::string ToString() override { return "NCC"; }
    EGPHHNodeType GetNodeType() const override { return EGPHHNodeType::Terminal; }
    bool IsTerminal() const override { return true; }
};

// Constant value (-1 to 1)
class CConstant : public AGPHHNode {
public:
    CConstant(float val) : m_Value(val) {}
    
    float Evaluate(const SGPHHContext& context) override {
        return m_Value;
    }
    AGPHHNode* Clone() override { return new CConstant(m_Value); }
    std::string ToString() override { 
        std::stringstream ss;
        ss << m_Value;
        return ss.str();
    }
    EGPHHNodeType GetNodeType() const override { return EGPHHNodeType::Terminal; }
    bool IsTerminal() const override { return true; }

private:
    float m_Value;
};
