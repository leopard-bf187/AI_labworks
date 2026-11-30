#pragma once

#include "ExperimentManager.h"

// Creates a new directory in the working directory. Never overwrites previous exports.
// On a partial failure outDirectory identifies the directory containing partial files.
bool ExportExperimentHistory(const CExperimentManager& experiments, krystallic::Stdlib::String& outDirectory);
