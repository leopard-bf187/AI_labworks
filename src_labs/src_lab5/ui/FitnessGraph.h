#pragma once

#include "gui.h"
#include "genetic/ExperimentManager.h"

struct SFitnessGraphView
{
    const SExperimentResult* result = nullptr;
    uint selectedGeneration = 0;
    const CExperimentManager* experiments = nullptr;
    bool comparison = false;
    uint comparisonFirst = 0;
    uint comparisonCount = 0;
    uint comparisonGenerations = 0;
    krystallic::GUI::GUI_TEXT_REF comparisonLegend[4]{};
    krystallic::GUI::GUI_TEXT_REF yLabels[5]{};
    krystallic::GUI::GUI_TEXT_REF zeroLabel{};
    krystallic::GUI::GUI_TEXT_REF endLabel{};
    krystallic::GUI::GUI_TEXT_REF legend[4]{};
};

struct GUI_FITNESS_GRAPH_DESC
{
    SFitnessGraphView* view = nullptr;
};

class CFitnessGraphSystem final : public krystallic::GUI::IGUIControlSystem
{
public:
    static constexpr dword CONTROL_TYPE = 32;

    ERRCODE Register(krystallic::GUI::IGUIContext* context);
    ERRCODE OnCreate(krystallic::GUI::GUI_CONTROL_INITIAL_DATA* data, void* subtypeDescStructPtr, void* destStruct) override;
    ERRCODE OnDestroy(void* subtypeControlData) override;
    ERRCODE OnEvent(const krystallic::GUI::GUI_EVENT_DATA* evt, void* subtypeControlData) override;
    ERRCODE OnDraw(krystallic::GUI::IGUIRenderContext* rndContext, void* subtypeControlData, krystallic::GUI::GUI_RECT world, dword state, dword style, dword flags) override;

private:
    static void ConstructData(uint startPos, uint count, void* controlArray);
    static void DestructData(uint startPos, uint count, void* controlArray);
};
