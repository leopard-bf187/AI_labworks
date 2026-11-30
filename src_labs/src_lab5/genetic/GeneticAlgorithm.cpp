#include "GeneticAlgorithm.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
    constexpr double kPi = 3.14159265358979323846;
}

bool CGeneticAlgorithm::ValidateParams(const SGeneticAlgorithmParams& params)
{
    return params.populationSize >= 2 && params.populationSize <= 20 && params.generationCount >= 30 &&
        std::isfinite(params.crossoverProbability) && params.crossoverProbability >= 0.0 && params.crossoverProbability <= 1.0 &&
        std::isfinite(params.mutationProbability) && params.mutationProbability >= 0.0 && params.mutationProbability <= 1.0;
}

double CGeneticAlgorithm::Decode(TChromosome chromosome)
{
    return static_cast<double>(chromosome & kChromosomeMask) / kChromosomeMask;
}

double CGeneticAlgorithm::EvaluateVariant1(double x)
{
    return x * std::sin(6.0 * kPi * x) + 0.5 * std::cos(4.0 * kPi * x) + 1.0;
}

SParentSelection CGeneticAlgorithm::SelectParent(const std::vector<SGeneticIndividual>& population)
{
    std::uniform_int_distribution<unsigned int> index(0, static_cast<unsigned int>(population.size()) - 1);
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
    std::uniform_int_distribution<unsigned int> point(1, kChromosomeLength - 1);

    next.population.reserve(params.populationSize);
    next.reproduction.reserve((params.populationSize + 1) / 2);

    while (next.population.size() < params.populationSize)
    {
        SReproduction record{};
        record.parents[0] = SelectParent(previous.population);
        record.parents[1] = SelectParent(previous.population);

        const unsigned int a = previous.population[record.parents[0].selectedIndex].chromosome;
        const unsigned int b = previous.population[record.parents[1].selectedIndex].chromosome;
        unsigned int children[2] = {a, b};

        if (crossover(m_random))
        {
            record.crossoverPoint = point(m_random);
            const unsigned int lowMask = (1u << (kChromosomeLength - record.crossoverPoint)) - 1u;
            const unsigned int highMask = kChromosomeMask ^ lowMask;
            children[0] = (a & highMask) | (b & lowMask);
            children[1] = (b & highMask) | (a & lowMask);
        }

        record.firstChildIndex = static_cast<unsigned int>(next.population.size());
        record.childCount = std::min(2u, params.populationSize - record.firstChildIndex);

        // Keep exactly N individuals, including when N is odd.
        for (unsigned int i = 0; i < record.childCount; ++i)
        {
            SOffspring& child = record.children[i];
            child.beforeMutation = static_cast<TChromosome>(children[i]);
            for (unsigned int bit = 0; bit < kChromosomeLength; ++bit)
            {
                if (mutation(m_random))
                    child.mutationMask |= static_cast<TChromosome>(1u << bit);
            }

            child.chromosome = static_cast<TChromosome>(child.beforeMutation ^ child.mutationMask);
            SGeneticIndividual individual{};
            individual.chromosome = child.chromosome;
            next.population.push_back(individual);
        }
        next.reproduction.push_back(record);
    }
}

bool CGeneticAlgorithm::EvaluateGeneration(SGeneration& generation, TFitnessFunction fitnessFunction, SExperimentResult& result) const
{
    SGenerationStats& stats = generation.stats;
    bool seen[kChromosomeMask + 1]{};
    double sum = 0.0;

    for (unsigned int i = 0; i < generation.population.size(); ++i)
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

    stats.avgFitness = sum / static_cast<double>(generation.population.size());
    stats.bestSoFarFitness = result.bestIndividual.fitness;
    return true;
}

EGeneticStatus CGeneticAlgorithm::Run(const SGeneticAlgorithmParams& params, SExperimentResult& result, TFitnessFunction fitnessFunction)
{
    // Copy first, also allowing Run(result.params, result).
    const SGeneticAlgorithmParams settings = params;
    result = {};
    result.params = settings;
    if (!ValidateParams(settings) || !fitnessFunction)
        return result.status = EGeneticStatus::InvalidParameters;

    m_random.seed(settings.seed);
    std::uniform_int_distribution<unsigned int> chromosome(0, kChromosomeMask);

    SGeneration initial{};
    initial.population.reserve(settings.populationSize);
    for (unsigned int i = 0; i < settings.populationSize; ++i)
    {
        SGeneticIndividual individual{};
        individual.chromosome = static_cast<TChromosome>(chromosome(m_random));
        initial.population.push_back(individual);
    }

    if (!EvaluateGeneration(initial, fitnessFunction, result))
        return result.status = EGeneticStatus::InvalidFitness;

    result.generations.push_back(std::move(initial));

    // Generation 0 is the initial population. G evolutionary transitions follow.
    for (unsigned int step = 0; step < settings.generationCount; ++step)
    {
        SGeneration next{};
        next.index = step + 1;
        CreateOffspring(result.generations.back(), settings, next);
        if (!EvaluateGeneration(next, fitnessFunction, result))
            return result.status = EGeneticStatus::InvalidFitness;
        result.generations.push_back(std::move(next));
    }

    return result.status = EGeneticStatus::Success;
}
