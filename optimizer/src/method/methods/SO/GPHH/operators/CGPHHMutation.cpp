#include "CGPHHMutation.h"

CGPHHMutation::CGPHHMutation(int maxDepth, const std::vector<std::string>& terminals, const std::vector<std::string>& functions)
    : m_MaxDepth(maxDepth), m_Terminals(terminals), m_Functions(functions) {
}

void CGPHHMutation::Mutate(SProblemEncoding& problemEncoding, AIndividual &child) {
    CGPHHIndividual& ind = static_cast<CGPHHIndividual&>(child);
    
    std::vector<GPHHUtils::NodeInfo> nodes;
    GPHHUtils::CollectNodesInfo(ind.m_Root, nullptr, false, nodes);
    
    if (nodes.empty()) return;
    
    int idx = rand() % nodes.size();
    
    // Generate new subtree
    // We should probably limit depth based on where we are attaching it, 
    // but for now just use maxDepth or a smaller value (e.g. 2-4) for mutation to avoid bloat.
    // Let's use a small depth for mutation like 2-4.
    int mutationDepth = 2 + (rand() % 3); 
    if (mutationDepth > m_MaxDepth) mutationDepth = m_MaxDepth;
    
    AGPHHNode* newSubtree = GPHHUtils::GenerateRandomTree(mutationDepth, m_Terminals, m_Functions, false);
    
    // Replace
    GPHHUtils::ReplaceNode(ind.m_Root, nodes[idx], newSubtree);
}
