#include "GeneticLog.h"

using namespace krystallic;

void WriteGeneticLog(FILE* stream, const SExperimentResult& result)
{
    if (result.status != EGeneticStatus::Success)
    {
        std::fprintf(stream, "Ошибка эксперимента, статус: %u\n", static_cast<uint>(result.status));
        return;
    }

    const SGeneticAlgorithmParams& params = result.params;
    std::fprintf(stream, "N=%u L=%u pc=%.6f pm=%.6f G=%u seed=%u\n", params.populationSize, g_chromosomeLength, params.crossoverProbability, params.mutationProbability, params.generationCount, params.seed);
    std::fprintf(stream, "Селекция: турнир из двух особей; кроссовер: одноточечный; мутация: независимая побитовая; без элитизма.\n");

    for (const SGeneration& generation : result.generations)
    {
        std::fprintf(stream, "\nПоколение %u\n", generation.index);

        if (generation.index == 0)
            std::fprintf(stream, "Случайная начальная популяция.\n");
        else
        {
            const SGeneration& previous = result.generations[generation.index - 1];
            std::fprintf(stream, "Размножение особей поколения %u:\n", previous.index);
            for (const SReproduction& record : generation.reproduction)
            {
                for (uint p = 0; p < 2; ++p)
                {
                    const SParentSelection& parent = record.parents[p];
                    const SGeneticIndividual& individual = previous.population[parent.selectedIndex];
                    const Stdlib::String bits = ChromosomeToString(individual.chromosome);
                    std::fprintf(stream, "  Родитель %u: турнир #%u против #%u, выбран #%u (%s, fitness=%.6f)\n", p + 1, parent.firstCandidate + 1, parent.secondCandidate + 1, parent.selectedIndex + 1, bits.CStr(), individual.fitness);
                }

                if (record.crossoverPoint)
                    std::fprintf(stream, "  Кроссовер: да, точка=%u (от старшего бита)\n", record.crossoverPoint);
                else
                    std::fprintf(stream, "  Кроссовер: нет\n");

                for (uint i = 0; i < record.childCount; ++i)
                {
                    const SOffspring& child = record.children[i];
                    const uint childIndex = record.firstChildIndex + i + 1;
                    const Stdlib::String before = ChromosomeToString(child.beforeMutation);
                    const Stdlib::String after = ChromosomeToString(child.chromosome);
                    std::fprintf(stream, "  Потомок #%u: %s -> %s\n", childIndex, before.CStr(), after.CStr());
                    if (!child.mutationMask)
                        std::fprintf(stream, "    Мутация: нет\n");
                    for (uint bit = 0; bit < g_chromosomeLength; ++bit)
                    {
                        const uint mask = 1u << (g_chromosomeLength - 1 - bit);
                        if (child.mutationMask & mask)
                            std::fprintf(stream, "    Мутация: особь #%u, бит %u изменён %d -> %d\n", childIndex, bit + 1, (child.beforeMutation & mask) ? 1 : 0, (child.chromosome & mask) ? 1 : 0);
                    }
                }
            }
        }

        std::fprintf(stream, "Популяция:\n");
        for (uint i = 0; i < generation.population.Size(); ++i)
        {
            const SGeneticIndividual& individual = generation.population[i];
            const Stdlib::String bits = ChromosomeToString(individual.chromosome);
            std::fprintf(stream, "  #%u | %s | b=%u | x=%.6f | fitness=%.6f\n", i + 1, bits.CStr(), static_cast<uint>(individual.chromosome), individual.x, individual.fitness);
        }

        const SGenerationStats& stats = generation.stats;
        std::fprintf(stream, "Статистика: минимум=%.6f среднее=%.6f максимум=%.6f лучший_за_все_поколения=%.6f уникальных=%u\n", stats.minFitness, stats.avgFitness, stats.maxFitness, stats.bestSoFarFitness, stats.uniqueCount);
    }

    const SGeneticIndividual& best = result.bestIndividual;
    const Stdlib::String bits = ChromosomeToString(best.chromosome);
    std::fprintf(stream, "\nЛучшая особь: %s | b=%u | x=%.6f | fitness=%.6f | поколение=%u | особь #%u\n", bits.CStr(), static_cast<uint>(best.chromosome), best.x, best.fitness, result.bestGeneration, result.bestIndex + 1);
}
