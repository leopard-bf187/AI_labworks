#include "genetic/GeneticAlgorithm.h"
#include "genetic/GeneticLog.h"

#include <charconv>
#include <cstdlib>
#include <cstring>
#include <iostream>

namespace
{
    template<typename T> bool ParseUnsigned(const char* text, T& value)
    {
        const char* end = text + std::strlen(text);
        const auto result = std::from_chars(text, end, value);
        return result.ec == std::errc{} && result.ptr == end;
    }

    bool ParseProbability(const char* text, double& value)
    {
        char* end = nullptr;
        value = std::strtod(text, &end);
        return end != text && *end == '\0';
    }
}

int main(int argc, char** argv)
{
    SGeneticAlgorithmParams params{};
    if (argc != 1 && (argc != 6 || !ParseUnsigned(argv[1], params.populationSize) || !ParseProbability(argv[2], params.crossoverProbability) ||
        !ParseProbability(argv[3], params.mutationProbability) || !ParseUnsigned(argv[4], params.generationCount) || !ParseUnsigned(argv[5], params.seed)))
    {
        std::cerr << "Usage: AI_Lab5 [N pc pm G seed]\n";
        return 1;
    }

    CGeneticAlgorithm algorithm;
    SExperimentResult result{};
    if (algorithm.Run(params, result) != EGeneticStatus::Success)
    {
        std::cerr << "Invalid parameters or fitness. N: 2..20, pc/pm: 0..1, G: >=30.\n";
        return 1;
    }

    WriteGeneticLog(std::cout, result);
    return 0;
}
