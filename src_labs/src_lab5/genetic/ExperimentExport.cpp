#include "ExperimentExport.h"
#include "GeneticLog.h"

#include <cstdio>
#include <cerrno>
#include <direct.h>

using namespace krystallic;

namespace
{
    bool CreateExportDirectory(Stdlib::String& directory)
    {
        char path[64];
        for (uint i = 1; i <= 9999; ++i)
        {
            std::snprintf(path, sizeof(path), "Lab5Results_%04u", i);
            if (_mkdir(path) == 0)
            {
                directory = path;
                return true;
            }

            if (errno != EEXIST)
                return false;
        }
        return false;
    }

    FILE* OpenExportFile(const Stdlib::String& directory, const char* name)
    {
        Stdlib::String path(directory);
        path.Append("/");
        path.Append(name);

        FILE* stream = nullptr;
        if (fopen_s(&stream, path.CStr(), "wb") != 0)
            return nullptr;

        // UTF-8 BOM permits direct opening in Windows editors and spreadsheets.
        std::fputs("\xEF\xBB\xBF", stream);
        return stream;
    }

    bool CloseExportFile(FILE* stream)
    {
        const bool valid = std::ferror(stream) == 0;
        return std::fclose(stream) == 0 && valid;
    }

    bool ExportSummary(const CExperimentManager& experiments, const Stdlib::String& directory)
    {
        FILE* stream = OpenExportFile(directory, "summary.csv");
        if (!stream)
            return false;

        std::fputs("experiment;N;L;pc;pm;G;seed;chromosome;b;x;best_fitness;best_generation;final_min;final_avg;final_max;crossovers;mutated_bits;unique_chromosomes\n", stream);

        for (uint i = 0; i < experiments.GetCount(); ++i)
        {
            const SExperimentResult& result = *experiments.GetResult(i);
            const SGeneticAlgorithmParams& p = result.params;
            const SGeneticIndividual& best = result.bestIndividual;
            const SGenerationStats& finalStats = result.generations.Back().stats;

            uint crossovers = 0;
            uint mutatedBits = 0;
            uint uniqueCount = 0;
            bool seen[g_chromosomeMask + 1]{};
            for (const SGeneration& generation : result.generations)
            {
                for (const SGeneticIndividual& individual : generation.population)
                {
                    if (!seen[individual.chromosome])
                    {
                        seen[individual.chromosome] = true;
                        ++uniqueCount;
                    }
                }

                for (const SReproduction& record : generation.reproduction)
                {
                    if (record.crossoverPoint)
                        ++crossovers;
                    for (uint child = 0; child < record.childCount; ++child)
                    {
                        for (uint bit = 0; bit < g_chromosomeLength; ++bit)
                            if (record.children[child].mutationMask & (1u << bit))
                                ++mutatedBits;
                    }
                }
            }

            const Stdlib::String bits = ChromosomeToString(best.chromosome);
            std::fprintf(stream, "%u;%u;%u;%.6f;%.6f;%u;%u;%s;%u;%.6f;%.6f;%u;%.6f;%.6f;%.6f;%u;%u;%u\n", i + 1, p.populationSize, g_chromosomeLength, p.crossoverProbability, p.mutationProbability, p.generationCount, p.seed, bits.CStr(), static_cast<uint>(best.chromosome), best.x, best.fitness, result.bestGeneration, finalStats.minFitness, finalStats.avgFitness, finalStats.maxFitness, crossovers, mutatedBits, uniqueCount);
        }
        return CloseExportFile(stream);
    }

    bool ExportGenerations(const CExperimentManager& experiments, const Stdlib::String& directory)
    {
        FILE* stream = OpenExportFile(directory, "generations.csv");
        if (!stream)
            return false;
        std::fputs("experiment;generation;min_fitness;avg_fitness;max_fitness;best_so_far;unique_count\n", stream);

        for (uint i = 0; i < experiments.GetCount(); ++i)
        {
            const SExperimentResult& result = *experiments.GetResult(i);
            for (const SGeneration& generation : result.generations)
            {
                const SGenerationStats& stats = generation.stats;
                std::fprintf(stream, "%u;%u;%.6f;%.6f;%.6f;%.6f;%u\n", i + 1, generation.index, stats.minFitness, stats.avgFitness, stats.maxFitness, stats.bestSoFarFitness, stats.uniqueCount);
            }
        }
        return CloseExportFile(stream);
    }

    bool ExportPopulations(const CExperimentManager& experiments, const Stdlib::String& directory)
    {
        FILE* stream = OpenExportFile(directory, "population.csv");
        if (!stream)
            return false;
        std::fputs("experiment;generation;individual;chromosome;b;x;fitness\n", stream);

        for (uint i = 0; i < experiments.GetCount(); ++i)
        {
            const SExperimentResult& result = *experiments.GetResult(i);
            for (const SGeneration& generation : result.generations)
            {
                for (uint j = 0; j < generation.population.Size(); ++j)
                {
                    const SGeneticIndividual& individual = generation.population[j];
                    const Stdlib::String bits = ChromosomeToString(individual.chromosome);
                    std::fprintf(stream, "%u;%u;%u;%s;%u;%.6f;%.6f\n", i + 1, generation.index, j + 1, bits.CStr(), static_cast<uint>(individual.chromosome), individual.x, individual.fitness);
                }
            }
        }
        return CloseExportFile(stream);
    }

    bool ExportLogs(const CExperimentManager& experiments, const Stdlib::String& directory)
    {
        for (uint i = 0; i < experiments.GetCount(); ++i)
        {
            char name[64];
            std::snprintf(name, sizeof(name), "experiment_%04u.txt", i + 1);
            FILE* stream = OpenExportFile(directory, name);
            if (!stream)
                return false;

            WriteGeneticLog(stream, *experiments.GetResult(i));
            if (!CloseExportFile(stream))
                return false;
        }
        return true;
    }
}

bool ExportExperimentHistory(const CExperimentManager& experiments, Stdlib::String& outDirectory)
{
    outDirectory.Clear();
    if (!experiments.GetCount() || !CreateExportDirectory(outDirectory))
        return false;

    return ExportSummary(experiments, outDirectory) && ExportGenerations(experiments, outDirectory) && ExportPopulations(experiments, outDirectory) && ExportLogs(experiments, outDirectory);
}
