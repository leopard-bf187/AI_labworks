#pragma once

#include "GeneticTypes.h"

#include <random>

class CGeneticAlgorithm
{
private:
    std::mt19937 m_random;

    SParentSelection SelectParent(const krystallic::Stdlib::Vector<SGeneticIndividual>& population);
    void CreateOffspring(const SGeneration& previous, const SGeneticAlgorithmParams& params, SGeneration& next);
    bool EvaluateGeneration(SGeneration& generation, FitnessFunctionFn fitnessFunction, SExperimentResult& result) const;

public:
    static bool ValidateParams(const SGeneticAlgorithmParams& params);
    static double Decode(Chromosome chromosome);
    static double EvaluateVariant1(double x);

    EGeneticStatus Run(const SGeneticAlgorithmParams& params, SExperimentResult& result, FitnessFunctionFn fitnessFunction = EvaluateVariant1);
};
