#pragma once

#include "pch.h"
#include "stdlib/std_Array.h"
#include "stdlib/std_Vector.h"
#include "stdlib/std_String.h"

inline constexpr uint g_chromosomeLength = 4;
inline constexpr uint g_chromosomeMask = (1u << g_chromosomeLength) - 1u;

using Chromosome = uint8;
using FitnessFunctionFn = double (*)(double);

inline krystallic::Stdlib::String ChromosomeToString(Chromosome chromosome)
{
    char bits[g_chromosomeLength + 1]{};
    for (uint i = 0; i < g_chromosomeLength; ++i)
        bits[i] = (chromosome & (1u << (g_chromosomeLength - 1 - i))) ? '1' : '0';
    return krystallic::Stdlib::String(bits);
}

enum class EGeneticStatus : uint
{
    NotRun,
    Success,
    InvalidParameters,
    InvalidFitness
};

struct SGeneticAlgorithmParams
{
    uint populationSize = 4;
    uint generationCount = 30;
    double crossoverProbability = 0.8;
    double mutationProbability = 0.05;
    uint32 seed = 42;
};

struct SGeneticIndividual
{
    Chromosome chromosome = 0;
    double x = 0.0;
    double fitness = 0.0;
};

struct SGenerationStats
{
    double minFitness = 0.0;
    double avgFitness = 0.0;
    double maxFitness = 0.0;
    double bestSoFarFitness = 0.0;
    uint bestIndex = 0;
    uint uniqueCount = 0;
};

// All individual indices are zero-based. The log displays one-based numbers.
struct SParentSelection
{
    uint firstCandidate = 0;
    uint secondCandidate = 0;
    uint selectedIndex = 0;
};

struct SOffspring
{
    Chromosome beforeMutation = 0;
    Chromosome chromosome = 0;
    Chromosome mutationMask = 0;
};

struct SReproduction
{
    krystallic::Stdlib::Array<SParentSelection, 2> parents{};
    // Zero means crossover was skipped; 1..3 counts bits from the MSB.
    uint crossoverPoint = 0;
    uint firstChildIndex = 0;
    uint childCount = 0;
    krystallic::Stdlib::Array<SOffspring, 2> children{};
};

struct SGeneration
{
    uint index = 0;
    krystallic::Stdlib::Vector<SGeneticIndividual> population;
    SGenerationStats stats{};
    // Operations that produced this population from the preceding generation.
    krystallic::Stdlib::Vector<SReproduction> reproduction;
};

struct SExperimentResult
{
    EGeneticStatus status = EGeneticStatus::NotRun;
    SGeneticAlgorithmParams params{};
    krystallic::Stdlib::Vector<SGeneration> generations;
    SGeneticIndividual bestIndividual{};
    uint bestGeneration = 0;
    uint bestIndex = 0;
};
