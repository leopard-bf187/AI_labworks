#include "ExperimentManager.h"

#include <utility>

EGeneticStatus CExperimentManager::Run(const SGeneticAlgorithmParams& params, FitnessFunctionFn fitnessFunction)
{
    SExperimentResult result{};
    const EGeneticStatus status = m_algorithm.Run(params, result, fitnessFunction);
    if (status == EGeneticStatus::Success)
        m_results.PushBack(std::move(result));
    return status;
}

uint CExperimentManager::GetCount() const
{
    return m_results.Size();
}

const SExperimentResult* CExperimentManager::GetResult(uint index) const
{
    return index < m_results.Size() ? &m_results[index] : nullptr;
}

void CExperimentManager::Clear()
{
    m_results.Reset();
}
