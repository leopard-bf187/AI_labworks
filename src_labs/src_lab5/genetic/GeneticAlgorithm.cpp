#include "GeneticAlgorithm.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
    constexpr double g_pi = 3.14159265358979323846;
}

bool CGeneticAlgorithm::ValidateParams(const SGeneticAlgorithmParams& params)
{
    return params.populationSize >= 2 && params.populationSize <= 20 && params.generationCount >= 30 &&
        std::isfinite(params.crossoverProbability) && params.crossoverProbability >= 0.0 && params.crossoverProbability <= 1.0 &&
        std::isfinite(params.mutationProbability) && params.mutationProbability >= 0.0 && params.mutationProbability <= 1.0;
}

double CGeneticAlgorithm::Decode(Chromosome chromosome)
{
    return static_cast<double>(chromosome & g_chromosomeMask) / g_chromosomeMask;
}

double CGeneticAlgorithm::EvaluateVariant1(double x)
{
    return x * std::sin(6.0 * g_pi * x) + 0.5 * std::cos(4.0 * g_pi * x) + 1.0;
}

SParentSelection CGeneticAlgorithm::SelectParent(const krystallic::Stdlib::Vector<SGeneticIndividual>& population)
{
    std::uniform_int_distribution<uint> index(0, static_cast<uint>(population.Size()) - 1);
    SParentSelection selection{};
    // Tournament of two candidates sampled independently with replacement.
    selection.firstCandidate = index(m_random);
    selection.secondCandidate = index(m_random);
    selection.selectedIndex = population[selection.secondCandidate].fitness > population[selection.firstCandidate].fitness ?
        selection.secondCandidate : selection.firstCandidate;
    return selection;
}

void CGeneticAlgorithm::CreateOffspring(const SGeneration& previous, const SGeneticAlgorithmParams& params, SGeneration& next)
{
    std::bernoulli_distribution crossover(params.crossoverProbability);
    std::bernoulli_distribution mutation(params.mutationProbability);
    std::uniform_int_distribution<uint> point(1, g_chromosomeLength - 1);

    next.population.Reserve(params.populationSize);
    next.reproduction.Reserve((params.populationSize + 1) / 2);

    while (next.population.Size() < params.populationSize)
    {
        SReproduction record{};
        record.parents[0] = SelectParent(previous.population);
        record.parents[1] = SelectParent(previous.population);

        const uint a = previous.population[record.parents[0].selectedIndex].chromosome;
        const uint b = previous.population[record.parents[1].selectedIndex].chromosome;
        uint children[2] = {a, b};

        if (crossover(m_random))
        {
            record.crossoverPoint = point(m_random);
            const uint lowMask = (1u << (g_chromosomeLength - record.crossoverPoint)) - 1u;
            const uint highMask = g_chromosomeMask ^ lowMask;
            children[0] = (a & highMask) | (b & lowMask);
            children[1] = (b & highMask) | (a & lowMask);
        }

        record.firstChildIndex = static_cast<uint>(next.population.Size());
        record.childCount = std::min(2u, params.populationSize - record.firstChildIndex);

        // Keep exactly N individuals, including when N is odd.
        for (uint i = 0; i < record.childCount; ++i)
        {
            SOffspring& child = record.children[i];
            child.beforeMutation = static_cast<Chromosome>(children[i]);
            for (uint bit = 0; bit < g_chromosomeLength; ++bit)
            {
                if (mutation(m_random))
                    child.mutationMask |= static_cast<Chromosome>(1u << bit);
            }

            child.chromosome = static_cast<Chromosome>(child.beforeMutation ^ child.mutationMask);
            SGeneticIndividual individual{};
            individual.chromosome = child.chromosome;
            next.population.PushBack(individual);
        }
        next.reproduction.PushBack(record);
    }
}

bool CGeneticAlgorithm::EvaluateGeneration(SGeneration& generation, FitnessFunctionFn fitnessFunction, SExperimentResult& result) const
{
    SGenerationStats& stats = generation.stats;
    bool seen[g_chromosomeMask + 1]{};
    double sum = 0.0;

    for (uint i = 0; i < generation.population.Size(); ++i)
    {
        SGeneticIndividual& individual = generation.population[i];
        individual.x = Decode(individual.chromosome);
        individual.fitness = fitnessFunction(individual.x);
        if (!std::isfinite(individual.fitness))
            return false;

        if (i == 0 || individual.fitness < stats.minFitness)
            stats.minFitness = individual.fitness;
        if (i == 0 || individual.fitness > stats.maxFitness)
        {
            stats.maxFitness = individual.fitness;
            stats.bestIndex = i;
        }

        if ((generation.index == 0 && i == 0) || individual.fitness > result.bestIndividual.fitness)
        {
            result.bestIndividual = individual;
            result.bestGeneration = generation.index;
            result.bestIndex = i;
        }

        if (!seen[individual.chromosome])
        {
            seen[individual.chromosome] = true;
            ++stats.uniqueCount;
        }

        sum += individual.fitness;
    }

    stats.avgFitness = sum / static_cast<double>(generation.population.Size());
    stats.bestSoFarFitness = result.bestIndividual.fitness;
    return true;
}

EGeneticStatus CGeneticAlgorithm::Run(const SGeneticAlgorithmParams& params, SExperimentResult& result, FitnessFunctionFn fitnessFunction)
{
    // Copy first, also allowing Run(result.params, result).
    const SGeneticAlgorithmParams settings = params;
    result = {};
    result.params = settings;
    if (!ValidateParams(settings) || !fitnessFunction)
        return result.status = EGeneticStatus::InvalidParameters;

    m_random.seed(settings.seed);
    std::uniform_int_distribution<uint> chromosome(0, g_chromosomeMask);

    SGeneration initial{};
    initial.population.Reserve(settings.populationSize);
    for (uint i = 0; i < settings.populationSize; ++i)
    {
        SGeneticIndividual individual{};
        individual.chromosome = static_cast<Chromosome>(chromosome(m_random));
        initial.population.PushBack(individual);
    }

    if (!EvaluateGeneration(initial, fitnessFunction, result))
        return result.status = EGeneticStatus::InvalidFitness;

    result.generations.PushBack(std::move(initial));

    // Generation 0 is the initial population. G evolutionary transitions follow.
    for (uint step = 0; step < settings.generationCount; ++step)
    {
        SGeneration next{};
        next.index = step + 1;
        CreateOffspring(result.generations.Back(), settings, next);
        if (!EvaluateGeneration(next, fitnessFunction, result))
            return result.status = EGeneticStatus::InvalidFitness;
        result.generations.PushBack(std::move(next));
    }

    return result.status = EGeneticStatus::Success;
}
