#include "GeneticLog.h"

#include <bitset>
#include <iomanip>
#include <ostream>

namespace
{
    std::bitset<kChromosomeLength> Bits(TChromosome chromosome)
    {
        return std::bitset<kChromosomeLength>(chromosome);
    }
}

void WriteGeneticLog(std::ostream& stream, const SExperimentResult& result)
{
    if (result.status != EGeneticStatus::Success)
    {
        stream << "Experiment failed, status: " << static_cast<unsigned int>(result.status) << '\n';
        return;
    }

    const SGeneticAlgorithmParams& params = result.params;
    stream << std::fixed << std::setprecision(6);
    stream << "N=" << params.populationSize << " L=" << kChromosomeLength << " pc=" << params.crossoverProbability
        << " pm=" << params.mutationProbability << " G=" << params.generationCount << " seed=" << params.seed << '\n';
    stream << "Selection: tournament of two; crossover: one point; mutation: independent bit flips; no elitism.\n";

    for (const SGeneration& generation : result.generations)
    {
        stream << "\nGeneration " << generation.index << '\n';

        if (generation.index == 0)
            stream << "Random initial population.\n";
        else
        {
            const SGeneration& previous = result.generations[generation.index - 1];
            stream << "Reproduction from generation " << previous.index << ":\n";
            for (const SReproduction& record : generation.reproduction)
            {
                for (unsigned int p = 0; p < 2; ++p)
                {
                    const SParentSelection& parent = record.parents[p];
                    const SGeneticIndividual& individual = previous.population[parent.selectedIndex];
                    stream << "  Parent " << p + 1 << ": tournament #" << parent.firstCandidate + 1
                        << " vs #" << parent.secondCandidate + 1 << ", selected #" << parent.selectedIndex + 1
                        << " (" << Bits(individual.chromosome) << ", fitness=" << individual.fitness << ")\n";
                }

                if (record.crossoverPoint)
                    stream << "  Crossover: yes, point=" << record.crossoverPoint << " (from MSB)\n";
                else
                    stream << "  Crossover: no\n";

                for (unsigned int i = 0; i < record.childCount; ++i)
                {
                    const SOffspring& child = record.children[i];
                    const unsigned int childIndex = record.firstChildIndex + i + 1;
                    stream << "  Child #" << childIndex << ": " << Bits(child.beforeMutation) << " -> " << Bits(child.chromosome) << '\n';
                    if (!child.mutationMask)
                        stream << "    Mutation: none\n";
                    for (unsigned int bit = 0; bit < kChromosomeLength; ++bit)
                    {
                        const unsigned int shift = kChromosomeLength - 1 - bit;
                        const unsigned int mask = 1u << shift;
                        if (child.mutationMask & mask)
                            stream << "    Mutation: individual #" << childIndex << ", bit " << bit + 1 << " changed "
                                << ((child.beforeMutation & mask) ? 1 : 0) << " -> " << ((child.chromosome & mask) ? 1 : 0) << '\n';
                    }
                }
            }
        }

        stream << "Population:\n";
        for (unsigned int i = 0; i < generation.population.size(); ++i)
        {
            const SGeneticIndividual& individual = generation.population[i];
            stream << "  #" << i + 1 << " | " << Bits(individual.chromosome) << " | b=" << static_cast<unsigned int>(individual.chromosome)
                << " | x=" << individual.x << " | fitness=" << individual.fitness << '\n';
        }

        const SGenerationStats& stats = generation.stats;
        stream << "Statistics: min=" << stats.minFitness << " avg=" << stats.avgFitness << " max=" << stats.maxFitness
            << " best-so-far=" << stats.bestSoFarFitness << " unique=" << stats.uniqueCount << '\n';
    }

    const SGeneticIndividual& best = result.bestIndividual;
    stream << "\nBest individual: " << Bits(best.chromosome) << " | b=" << static_cast<unsigned int>(best.chromosome)
        << " | x=" << best.x << " | fitness=" << best.fitness << " | generation=" << result.bestGeneration
        << " | individual #" << result.bestIndex + 1 << '\n';
}
