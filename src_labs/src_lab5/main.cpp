#include "app/Lab5App.h"
#include "genetic/GeneticAlgorithm.h"
#include "genetic/GeneticLog.h"

#include <cstdio>
#include <cstdlib>

#if defined(KRYSTALLIC_OS_WINNT)
#include <Windows.h>
#endif

using namespace krystallic;

namespace
{
    bool ParseUnsigned(const char* text, uint32& value)
    {
        if (!*text)
            return false;

        uint32 parsed = 0;
        for (const char* ch = text; *ch; ++ch)
        {
            if (*ch < '0' || *ch > '9')
                return false;
            const uint32 digit = static_cast<uint32>(*ch - '0');
            if (parsed > (0xFFFFFFFFu - digit) / 10u)
                return false;
            parsed = parsed * 10u + digit;
        }

        value = parsed;
        return true;
    }

    bool ParseProbability(const char* text, double& value)
    {
        char* end = nullptr;
        value = std::strtod(text, &end);
        return end != text && *end == '\0';
    }

    int RunConsole(int argc, char** argv)
    {
        SGeneticAlgorithmParams params{};
        if (argc != 1 && (argc != 6 || !ParseUnsigned(argv[1], params.populationSize) || !ParseProbability(argv[2], params.crossoverProbability) ||
            !ParseProbability(argv[3], params.mutationProbability) || !ParseUnsigned(argv[4], params.generationCount) || !ParseUnsigned(argv[5], params.seed)))
        {
            std::fprintf(stderr, "Использование: AI_Lab5 [--console | N pc pm G seed]\n");
            return 1;
        }

        CGeneticAlgorithm algorithm;
        SExperimentResult result{};
        if (algorithm.Run(params, result) != EGeneticStatus::Success)
        {
            std::fprintf(stderr, "Недопустимые параметры или fitness. N: 2..20, pc/pm: 0..1, G: >=30.\n");
            return 1;
        }

        WriteGeneticLog(stdout, result);
        return 0;
    }
}

int main(int argc, char** argv)
{
#if defined(KRYSTALLIC_OS_WINNT)
    const UINT previousCodePage = GetConsoleOutputCP();
    if (previousCodePage != 0)
        SetConsoleOutputCP(CP_UTF8);
#endif

    int exitCode = 0;
    if (argc > 1)
    {
        if (Stdlib::StrEq(argv[1], "--console"))
            exitCode = RunConsole(argc - 1, argv + 1);
        else
            exitCode = RunConsole(argc, argv);
    }
    else
    {
        CLab5App app;
        exitCode = app.Initialize() ? app.Run() : 1;
    }

#if defined(KRYSTALLIC_OS_WINNT)
    std::fflush(stdout);
    std::fflush(stderr);
    if (previousCodePage != 0)
        SetConsoleOutputCP(previousCodePage);
#endif
    return exitCode;
}
