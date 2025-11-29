#include "CGPHHIndividual.h"

CGPHHIndividual::CGPHHIndividual() : SSOIndividual(*(new SGenotype()), *(new std::vector<float>()), *(new std::vector<float>())), m_Root(nullptr) {
}

CGPHHIndividual::CGPHHIndividual(const CGPHHIndividual& other) : SSOIndividual(other), m_Root(nullptr) {
    if (other.m_Root) {
        m_Root = other.m_Root->Clone();
    }
}

CGPHHIndividual::~CGPHHIndividual() {
    Clear();
}

void CGPHHIndividual::Clear() {
    if (m_Root) {
        delete m_Root;
        m_Root = nullptr;
    }
}
