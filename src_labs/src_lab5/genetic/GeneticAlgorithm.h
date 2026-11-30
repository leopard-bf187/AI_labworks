#pragma once

#include "GeneticTypes.h"

#include <random>

class CGeneticAlgorithm
{
private:
    std::mt19937 m_random;

    SParentSelection SelectParent(const std::vector<SGeneticIndividual>& population);
    void CreateOffspring(const SGeneration& previous, const SGeneticAlgorithmParams& params, SGeneration& next);
    bool EvaluateGeneration(SGeneration& generation, TFitnessFunction fitnessFunction, SExperimentResult& result) const;

public:
    static bool ValidateParams(const SGeneticAlgorithmParams& params);
    static double Decode(TChromosome chromosome);
    static double EvaluateVariant1(double x);

    EGeneticStatus Run(const SGeneticAlgorithmParams& params, SExperimentResult& result, TFitnessFunction fitnessFunction = EvaluateVariant1);
};
