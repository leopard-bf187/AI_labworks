#pragma once

#include "GeneticAlgorithm.h"

class CExperimentManager
{
private:
    CGeneticAlgorithm m_algorithm;
    krystallic::Stdlib::Vector<SExperimentResult> m_results;

public:
    EGeneticStatus Run(const SGeneticAlgorithmParams& params, FitnessFunctionFn fitnessFunction = CGeneticAlgorithm::EvaluateVariant1);
    uint GetCount() const;
    const SExperimentResult* GetResult(uint index) const;
    void Clear();
};
