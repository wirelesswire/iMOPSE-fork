#pragma once

#include "nodes/AGPHHNode.h"
#include "nodes/terminals/CTerminals.h"
#include "nodes/functions/CFunctions.h"
#include <vector>
#include <string>
#include <random>
#include <iostream>

class GPHHUtils {
public:
    static AGPHHNode* GenerateRandomTree(int maxDepth, const std::vector<std::string>& terminals, const std::vector<std::string>& functions, bool full = false) {
        if (maxDepth <= 0) {
            return CreateTerminal(terminals[rand() % terminals.size()]);
        }

        bool isTerminal = false;
        if (!full) {
            // Grow method: chance to pick terminal earlier
            if (rand() % 2 == 0) isTerminal = true;
        }

        if (isTerminal) {
            return CreateTerminal(terminals[rand() % terminals.size()]);
        } else {
            std::string func = functions[rand() % functions.size()];
            AGPHHNode* left = GenerateRandomTree(maxDepth - 1, terminals, functions, full);
            AGPHHNode* right = GenerateRandomTree(maxDepth - 1, terminals, functions, full);
            return CreateFunction(func, left, right);
        }
    }

    static AGPHHNode* CreateTerminal(const std::string& name) {
        if (name == "Dist") return new CDist();
        if (name == "Demand") return new CDemand();
        if (name == "RC") return new CRemCapacity();
        if (name == "DRC") return new CDemandRemCapRatio();
        if (name == "NCC") return new CNextClosest();
        if (name == "Const") {
             // Random constant -1 to 1
             float val = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
             return new CConstant(val);
        }
        return new CConstant(0); // Fallback
    }

    static AGPHHNode* CreateFunction(const std::string& name, AGPHHNode* left, AGPHHNode* right) {
        if (name == "+") return new CAdd(left, right);
        if (name == "-") return new CSub(left, right);
        if (name == "*") return new CMul(left, right);
        if (name == "/") return new CDiv(left, right);
        if (name == "min") return new CMin(left, right);
        if (name == "max") return new CMax(left, right);
        // Fallback
        return new CAdd(left, right);
    }
    
    // Collect all nodes (as pointers to pointers, so we can modify the tree structure)
    static void CollectNodes(AGPHHNode*& node, std::vector<AGPHHNode**>& nodes) {
        if (!node) return;
        nodes.push_back(&node);
        
        CFunction* func = dynamic_cast<CFunction*>(node);
        if (func) {
             
        }
    }
    
    // Simpler approach: Flatten tree to list of nodes. Pick one.
    // To replace, if it's root, update root.
    // If it's child, we need parent.
    
    struct NodeInfo {
        AGPHHNode* node;
        AGPHHNode* parent;
        bool isLeftChild; // true if left, false if right
    };
    
    static void CollectNodesInfo(AGPHHNode* node, AGPHHNode* parent, bool isLeft, std::vector<NodeInfo>& info) {
        if (!node) return;
        info.push_back({node, parent, isLeft});
        
        CFunction* func = dynamic_cast<CFunction*>(node);
        if (func) {
            CollectNodesInfo(func->GetLeft(), node, true, info);
            CollectNodesInfo(func->GetRight(), node, false, info);
        }
    }
    
    static void ReplaceNode(AGPHHNode*& root, const NodeInfo& target, AGPHHNode* newNode) {
        if (target.parent == nullptr) {
            // It's root
            delete root;
            root = newNode;
        } else {
            CFunction* parentFunc = dynamic_cast<CFunction*>(target.parent);
            if (target.isLeftChild) {
                delete parentFunc->GetLeft();
                parentFunc->SetLeft(newNode);
            } else {
                delete parentFunc->GetRight();
                parentFunc->SetRight(newNode);
            }
        }
    }
    
    // Deep clone is handled by Clone().
    
    static int GetDepth(AGPHHNode* node) {
        if (!node) return 0;
        CFunction* func = dynamic_cast<CFunction*>(node);
        if (func) {
            return 1 + std::max(GetDepth(func->GetLeft()), GetDepth(func->GetRight()));
        }
        return 1;
    }
};
