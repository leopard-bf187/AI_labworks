#pragma once

#include "pch.h"
#include "gui.h"
#include "genetic/ExperimentManager.h"
#include "FitnessGraph.h"

class CLab5UI
{
private:
    enum EInputSlot : int
    {
        SLOT_POPULATION,
        SLOT_CROSSOVER,
        SLOT_MUTATION,
        SLOT_GENERATIONS,
        SLOT_SEED,
        SLOT_COUNT
    };

    static constexpr uint ROW_COUNT = 20;
    static constexpr uint EXPERIMENT_ROW_COUNT = 8;
    static constexpr uint MAX_GUI_GENERATIONS = 300;
    static constexpr uint MAX_GUI_SEED = 9999;

    struct SText
    {
        krystallic::GUI::GUI_TEXT_REF ref{};
        krystallic::RefCounted<krystallic::GUI::IGUIString> string;
    };

    CFitnessGraphSystem m_graphSystem;
    SFitnessGraphView m_graphView{};
    krystallic::RefCounted<krystallic::GUI::IGUIContext> m_context;
    krystallic::RefCounted<krystallic::GUI::IGUIStringTable> m_stringTable;
    krystallic::RefCounted<krystallic::GUI::IGUIFont> m_fonts[2];
    krystallic::GUI::GUI_TEXT_STYLE m_textStyle{};
    SText m_values[SLOT_COUNT];
    SText m_best;
    SText m_status;
    SText m_generation;
    SText m_stats;
    SText m_rows[ROW_COUNT];
    SText m_graphEnd;
    SText m_comparisonLegend[4];
    krystallic::RefCounted<krystallic::GUI::IGUIControlProxy> m_populationPanel;
    krystallic::RefCounted<krystallic::GUI::IGUIControlProxy> m_reproductionPanel;
    krystallic::RefCounted<krystallic::GUI::IGUIControlProxy> m_experimentPanel;
    const CExperimentManager* m_experiments = nullptr;
    uint m_selectedExperiment = 0;
    SText m_experimentSelection;
    SText m_experimentRows[EXPERIMENT_ROW_COUNT];
    SText m_pairTitle;
    SText m_parentRows[2];
    SText m_crossover;
    SText m_childRows[2];
    SText m_mutationRows[2];
    uint m_selectedPair = 0;
    SGeneticAlgorithmParams m_params{};
    int m_sliders[SLOT_COUNT] = {-1, -1, -1, -1, -1};
    int m_slotIDs[SLOT_COUNT] = {0, 1, 2, 3, 4};
    bool m_runRequested = false;

    bool LoadFonts();
    bool AddText(const char* id, const char* value, krystallic::GUI::GUI_TEXT_REF& ref);
    bool AddDynamicText(const char* id, const char* value, SText& text);
    bool CreateControls();
    bool CreateGenerationPanels(int parentIndex);
    bool CreateFrame(const char* id, int parentIndex, const krystallic::SIMDMath::CVector2& pos, const krystallic::SIMDMath::CVector2& size, int* outIndex);
    bool CreateGroup(const char* id, const char* title, int parentIndex, const krystallic::SIMDMath::CVector2& pos, const krystallic::SIMDMath::CVector2& size, int* outIndex);
    bool CreateLabel(const char* id, int parentIndex, const krystallic::SIMDMath::CVector2& pos, const krystallic::SIMDMath::CVector2& size, const krystallic::GUI::GUI_TEXT_REF& ref);
    bool CreateStaticLabel(const char* id, const char* value, int parentIndex, const krystallic::SIMDMath::CVector2& pos, const krystallic::SIMDMath::CVector2& size);
    bool CreateDynamicLabel(const char* id, const char* value, int parentIndex, const krystallic::SIMDMath::CVector2& pos, const krystallic::SIMDMath::CVector2& size, SText& text);
    bool CreateSlider(const char* id, int parentIndex, const krystallic::SIMDMath::CVector2& pos, float minValue, float maxValue, float value, float step, EInputSlot slot);
    bool CreateGraph(int parentIndex);
    bool CreateButton(const char* id, const char* title, int parentIndex, const krystallic::SIMDMath::CVector2& pos, const krystallic::SIMDMath::CVector2& size, ERRCODE (*callback)());
    void SetText(SText& destination, const char* text);
    void UpdateParameterLabels();
    void UpdatePopulation();
    void MoveGeneration(int delta);
    void MovePair(int delta);
    void UpdateReproduction();
    enum class EGenerationPanel
    {
        Population,
        Reproduction,
        Experiments
    };

    void ShowPanel(EGenerationPanel panel);
    void SelectExperiment(uint index);
    void MoveExperiment(int delta);
    void UpdateExperimentHistory();
    void UpdateGraphMode();
    void ExportExperiments();
    void SetResult(const SExperimentResult* result);

    static ERRCODE OnSliderChanged(int controlIndex, float oldValue, float newValue, void* userData);
    static ERRCODE OnRunPressed();
    static ERRCODE OnPreviousPressed();
    static ERRCODE OnNextPressed();
    static ERRCODE OnPopulationPressed();
    static ERRCODE OnReproductionPressed();
    static ERRCODE OnPreviousPairPressed();
    static ERRCODE OnNextPairPressed();
    static ERRCODE OnExperimentsPressed();
    static ERRCODE OnPreviousExperimentPressed();
    static ERRCODE OnNextExperimentPressed();
    static ERRCODE OnSingleGraphPressed();
    static ERRCODE OnCompareGraphPressed();
    static ERRCODE OnExportPressed();

public:
    bool Initialize(krystallic::GUI::IGUIRenderStrategy* renderer, float width, float height, const CExperimentManager* experiments);
    void Shutdown();
    void Update(float deltaTime);
    void Resize(float width, float height);

    krystallic::GUI::IGUIContext* GetContext();
    bool ConsumeRunRequest();
    const SGeneticAlgorithmParams& GetParams() const;
    void DetachExperimentView();
    void OnExperimentCompleted(EGeneticStatus status);
};
