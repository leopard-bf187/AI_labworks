#pragma once

#include <array>
#include <cstdint>
#include <vector>

inline constexpr unsigned int kChromosomeLength = 4;
inline constexpr unsigned int kChromosomeMask = (1u << kChromosomeLength) - 1u;

using TChromosome = std::uint8_t;
using TFitnessFunction = double (*)(double);

enum class EGeneticStatus : unsigned int
{
    NotRun,
    Success,
    InvalidParameters,
    InvalidFitness
};

struct SGeneticAlgorithmParams
{
    unsigned int populationSize = 4;
    unsigned int generationCount = 30;
    double crossoverProbability = 0.8;
    double mutationProbability = 0.05;
    std::uint32_t seed = 42;
};

struct SGeneticIndividual
{
    TChromosome chromosome = 0;
    double x = 0.0;
    double fitness = 0.0;
};

struct SGenerationStats
{
    double minFitness = 0.0;
    double avgFitness = 0.0;
    double maxFitness = 0.0;
    double bestSoFarFitness = 0.0;
    unsigned int bestIndex = 0;
    unsigned int uniqueCount = 0;
};

// All individual indices are zero-based. The log displays one-based numbers.
struct SParentSelection
{
    unsigned int firstCandidate = 0;
    unsigned int secondCandidate = 0;
    unsigned int selectedIndex = 0;
};

struct SOffspring
{
    TChromosome beforeMutation = 0;
    TChromosome chromosome = 0;
    TChromosome mutationMask = 0;
};

struct SReproduction
{
    std::array<SParentSelection, 2> parents{};
    // Zero means crossover was skipped; 1..3 counts bits from the MSB.
    unsigned int crossoverPoint = 0;
    unsigned int firstChildIndex = 0;
    unsigned int childCount = 0;
    std::array<SOffspring, 2> children{};
};

struct SGeneration
{
    unsigned int index = 0;
    std::vector<SGeneticIndividual> population;
    SGenerationStats stats{};
    // Operations that produced this population from the preceding generation.
    std::vector<SReproduction> reproduction;
};

struct SExperimentResult
{
    EGeneticStatus status = EGeneticStatus::NotRun;
    SGeneticAlgorithmParams params{};
    std::vector<SGeneration> generations;
    SGeneticIndividual bestIndividual{};
    unsigned int bestGeneration = 0;
    unsigned int bestIndex = 0;
};
