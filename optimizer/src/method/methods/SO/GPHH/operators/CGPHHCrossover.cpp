#include "CGPHHCrossover.h"

CGPHHCrossover::CGPHHCrossover(int maxDepth) : m_MaxDepth(maxDepth) {}

void CGPHHCrossover::Crossover(
        const SProblemEncoding& problemEncoding,
        AIndividual &firstParent,
        AIndividual &secondParent,
        AIndividual &firstChild,
        AIndividual &secondChild) {
    
    CGPHHIndividual& p1 = static_cast<CGPHHIndividual&>(firstParent);
    CGPHHIndividual& p2 = static_cast<CGPHHIndividual&>(secondParent);
    CGPHHIndividual& c1 = static_cast<CGPHHIndividual&>(firstChild);
    CGPHHIndividual& c2 = static_cast<CGPHHIndividual&>(secondChild);
    
    // Copy parents to children (assuming children are already created/allocated but empty or need overwrite)
    // Actually, CGA creates new individuals using copy constructor of parents, so c1 and c2 are already copies of p1 and p2.
    // But wait, CGA.cpp lines 69-70:
    // auto* firstChild = new SSOIndividual{*firstParent};
    // So they are copies.
    
    // We need to perform crossover on c1 and c2.
    
    std::vector<GPHHUtils::NodeInfo> nodes1;
    std::vector<GPHHUtils::NodeInfo> nodes2;
    
    GPHHUtils::CollectNodesInfo(c1.m_Root, nullptr, false, nodes1);
    GPHHUtils::CollectNodesInfo(c2.m_Root, nullptr, false, nodes2);
    
    if (nodes1.empty() || nodes2.empty()) return;
    
    int idx1 = rand() % nodes1.size();
    int idx2 = rand() % nodes2.size();
    
    // Swap subtrees
    // We need to be careful. If we swap pointers, we need to make sure we don't leak or double delete if we mess up.
    // But here we are swapping ownership.
    
    AGPHHNode* subtree1 = nodes1[idx1].node;
    AGPHHNode* subtree2 = nodes2[idx2].node;
    
    // Check depth constraint (optional but good)
    // int depth1 = GPHHUtils::GetDepth(subtree1);
    // int depth2 = GPHHUtils::GetDepth(subtree2);
    // ... logic to check if swap exceeds max depth ...
    
    // Perform swap
    //GPHHUtils::ReplaceNode(c1.m_Root, nodes1[idx1], subtree2);
    //GPHHUtils::ReplaceNode(c2.m_Root, nodes2[idx2], subtree1);
    
    // Note: ReplaceNode deletes the old node. But here we want to SWAP.
    // ReplaceNode implementation:
    // if (target.parent == nullptr) { delete root; root = newNode; }
    // else { ... delete child; set child = newNode; }
    
    // We don't want to delete the old node because it's being moved to the other tree!
    // So we need a SwapNode helper or modify ReplaceNode logic.
    
    // Let's implement swap logic directly here or add SwapNode to Utils.
    // Direct implementation:
    
    // Update parent 1 to point to subtree 2
    if (nodes1[idx1].parent == nullptr) {
        c1.m_Root = subtree2;
    } else {
        CFunction* parent = dynamic_cast<CFunction*>(nodes1[idx1].parent);
        if (nodes1[idx1].isLeftChild) parent->SetLeft(subtree2);
        else parent->SetRight(subtree2);
    }
    
    // Update parent 2 to point to subtree 1
    if (nodes2[idx2].parent == nullptr) {
        c2.m_Root = subtree1;
    } else {
        CFunction* parent = dynamic_cast<CFunction*>(nodes2[idx2].parent);
        if (nodes2[idx2].isLeftChild) parent->SetLeft(subtree1);
        else parent->SetRight(subtree1);
    }
}
