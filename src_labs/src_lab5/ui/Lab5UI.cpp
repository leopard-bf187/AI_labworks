#include "Lab5UI.h"
#include "genetic/ExperimentExport.h"

#include <cmath>
#include <cstdio>

using namespace krystallic;
using namespace krystallic::GUI;
using namespace krystallic::GUI::STDUI;
using namespace krystallic::SIMDMath;

namespace
{
    CLab5UI* g_activeUI = nullptr;
    static constexpr float g_mainFrameWidth = 2.0f;
    static constexpr dword g_leftLabel = GUI_STD_LABEL_ALIGN_LEFT | GUI_STD_LABEL_ALIGN_MIDDLE;
    static const char* g_buildID = KRYSTALLIC_BUILD_OUTPUT_DIRECTORY "." KRYSTALLIC_PLATFORM_SHORT "." KRYSTALLIC_BUILD_CONFIG_SHORT;
}

bool CLab5UI::LoadFonts()
{
    struct SFontInfo { const char* id; const char* path; };
    static const SFontInfo fonts[2] =
    {
        {"lab5_roboto", "SBoxData/UI/Fonts/Roboto-Regular.ttf"},
        {"lab5_roboto_condensed", "SBoxData/UI/Fonts/Roboto_Condensed-Regular.ttf"}
    };

    const dword ranges = GUI_GLYPH_RANGE_ASCII | GUI_GLYPH_RANGE_LATIN_EXT | GUI_GLYPH_RANGE_CYRILLIC;
    for (uint i = 0; i < 2; ++i)
    {
        RefCounted<Common::IBuffer> fontData;
        ERRCODE result = m_context->LoadFontFaceFromFileTTF(fonts[i].path, fontData.ReleaseAndGetAddressOf());
        if (result == GUI_ERR_OK)
            result = m_context->CreateFontFamilyObject(fonts[i].id, m_fonts[i].ReleaseAndGetAddressOf());
        if (result == GUI_ERR_OK)
            result = m_fonts[i]->AddFontStyleData(GUI_FONT_REGULAR, fontData.Get(), ranges, 16);
        if (result == GUI_ERR_OK)
            result = m_fonts[i]->Build();
        if (result != GUI_ERR_OK)
        {
            std::fprintf(stderr, "AI_Lab5: ошибка инициализации шрифта: %s (код %u)\n", fonts[i].path, unsigned(result));
            return false;
        }
        m_context->SetActiveFont(int(i), m_fonts[i].Get());
    }
    return true;
}

bool CLab5UI::AddText(const char* id, const char* value, GUI_TEXT_REF& ref)
{
    return m_stringTable->AddPlainString(id, value, &m_textStyle, &ref) == GUI_ERR_OK && ref.IsValid();
}

bool CLab5UI::AddDynamicText(const char* id, const char* value, SText& text)
{
    return AddText(id, value, text.ref) && m_stringTable->GetStringByID(id, text.string.ReleaseAndGetAddressOf()) == GUI_ERR_OK;
}

bool CLab5UI::CreateFrame(const char* id, int parentIndex, const CVector2& pos, const CVector2& size, int* outIndex)
{
    GUI_STD_FRAME_DESC frame{};
    frame.m_frameWidth = g_mainFrameWidth;

    GUI_CONTROL_DESC desc{};
    std::snprintf(desc.m_controlID, sizeof(desc.m_controlID), "%s", id);
    desc.m_type = GUI_STD_CONTROL_FRAME;
    desc.m_parentIndex = parentIndex;
    desc.m_initialState = GUI_STATE_VISIBLE | GUI_STATE_ENABLED;
    desc.m_pos = pos;
    desc.m_size = size;
    desc.m_subtypeControlDescPtr = &frame;
    return m_context->CreateControl(&desc, outIndex) == GUI_ERR_OK;
}

bool CLab5UI::CreateGroup(const char* id, const char* title, int parentIndex, const CVector2& pos, const CVector2& size, int* outIndex)
{
    GUI_STD_GROUPBOX_DESC group{};
    if (!AddText(id, title, group.m_text))
        return false;
    group.m_borderWidth = 1.5f;
    group.m_headerWidth = 220.0f;

    GUI_CONTROL_DESC desc{};
    std::snprintf(desc.m_controlID, sizeof(desc.m_controlID), "%s", id);
    desc.m_type = GUI_STD_CONTROL_GROUPBOX;
    desc.m_parentIndex = parentIndex;
    desc.m_initialState = GUI_STATE_VISIBLE | GUI_STATE_ENABLED;
    desc.m_pos = pos;
    desc.m_size = size;
    desc.m_subtypeControlDescPtr = &group;
    return m_context->CreateControl(&desc, outIndex) == GUI_ERR_OK;
}

bool CLab5UI::CreateLabel(const char* id, int parentIndex, const CVector2& pos, const CVector2& size, const GUI_TEXT_REF& ref)
{
    GUI_STD_LABEL_DESC label{};
    label.m_text = ref;
    label.m_pixelSize = 0.0f;
    label.m_flags = g_leftLabel;

    GUI_CONTROL_DESC desc{};
    std::snprintf(desc.m_controlID, sizeof(desc.m_controlID), "%s", id);
    desc.m_type = GUI_STD_CONTROL_LABEL;
    desc.m_parentIndex = parentIndex;
    desc.m_initialState = GUI_STATE_VISIBLE | GUI_STATE_ENABLED;
    desc.m_pos = pos;
    desc.m_size = size;
    desc.m_subtypeControlDescPtr = &label;
    return m_context->CreateControl(&desc) == GUI_ERR_OK;
}

bool CLab5UI::CreateStaticLabel(const char* id, const char* value, int parentIndex, const CVector2& pos, const CVector2& size)
{
    GUI_TEXT_REF ref{};
    return AddText(id, value, ref) && CreateLabel(id, parentIndex, pos, size, ref);
}

bool CLab5UI::CreateDynamicLabel(const char* id, const char* value, int parentIndex, const CVector2& pos, const CVector2& size, SText& text)
{
    return AddDynamicText(id, value, text) && CreateLabel(id, parentIndex, pos, size, text.ref);
}

bool CLab5UI::CreateSlider(const char* id, int parentIndex, const CVector2& pos, float minValue, float maxValue, float value, float step, EInputSlot slot)
{
    GUI_STD_SLIDER_DESC slider{};
    slider.m_min = minValue;
    slider.m_max = maxValue;
    slider.m_value = value;
    slider.m_step = step;
    slider.m_onValueChanged = OnSliderChanged;

    GUI_CONTROL_DESC desc{};
    std::snprintf(desc.m_controlID, sizeof(desc.m_controlID), "%s", id);
    desc.m_type = GUI_STD_CONTROL_SLIDER;
    desc.m_parentIndex = parentIndex;
    desc.m_initialState = GUI_STATE_ENABLED | GUI_STATE_VISIBLE;
    desc.m_controlFlags = GUI_FLAG_SUPPORTS_INPUT;
    desc.m_pos = pos;
    desc.m_size = CVector2(282.0f, 20.0f);
    desc.m_userData = &m_slotIDs[slot];
    desc.m_subtypeControlDescPtr = &slider;
    return m_context->CreateControl(&desc, &m_sliders[slot]) == GUI_ERR_OK;
}

bool CLab5UI::CreateButton(const char* id, const char* title, int parentIndex, const CVector2& pos, const CVector2& size, ERRCODE (*callback)())
{
    GUI_STD_BUTTON_DESC button{};
    if (!AddText(id, title, button.m_text))
        return false;
    button.m_pixelSize = 0.0f;
    button.m_onMouseClick = callback;

    GUI_CONTROL_DESC desc{};
    std::snprintf(desc.m_controlID, sizeof(desc.m_controlID), "%s", id);
    desc.m_type = GUI_STD_CONTROL_BUTTON;
    desc.m_parentIndex = parentIndex;
    desc.m_initialState = GUI_STATE_ENABLED | GUI_STATE_VISIBLE;
    desc.m_controlFlags = GUI_FLAG_SUPPORTS_INPUT;
    desc.m_pos = pos;
    desc.m_size = size;
    desc.m_subtypeControlDescPtr = &button;
    return m_context->CreateControl(&desc) == GUI_ERR_OK;
}

bool CLab5UI::CreateGraph(int parentIndex)
{
    const char* ticks[] = {"0.0", "0.5", "1.0", "1.5", "2.0"};
    const char* legend[] = {"Минимум", "Среднее", "Максимум", "Накопл. макс."};
    char id[64];
    for (uint i = 0; i < 5; ++i)
    {
        std::snprintf(id, sizeof(id), "fitnessY%u", i);
        if (!AddText(id, ticks[i], m_graphView.yLabels[i]))
            return false;
    }
    for (uint i = 0; i < 4; ++i)
    {
        std::snprintf(id, sizeof(id), "fitnessLegend%u", i);
        if (!AddText(id, legend[i], m_graphView.legend[i]))
            return false;
        std::snprintf(id, sizeof(id), "comparisonLegend%u", i);
        if (!AddDynamicText(id, " ", m_comparisonLegend[i]))
            return false;
        m_graphView.comparisonLegend[i] = m_comparisonLegend[i].ref;
    }
    if (!AddText("fitnessZero", "0", m_graphView.zeroLabel) || !AddDynamicText("fitnessEnd", "30", m_graphEnd))
        return false;
    m_graphView.endLabel = m_graphEnd.ref;

    GUI_FITNESS_GRAPH_DESC graph{};
    graph.view = &m_graphView;
    GUI_CONTROL_DESC desc{};
    std::snprintf(desc.m_controlID, sizeof(desc.m_controlID), "%s", "fitnessPlot");
    desc.m_type = CFitnessGraphSystem::CONTROL_TYPE;
    desc.m_parentIndex = parentIndex;
    desc.m_initialState = GUI_STATE_VISIBLE | GUI_STATE_ENABLED;
    desc.m_pos = CVector2(8.0f, 75.0f);
    desc.m_size = CVector2(654.0f, 220.0f);
    desc.m_subtypeControlDescPtr = &graph;
    return m_context->CreateControl(&desc) == GUI_ERR_OK;
}

bool CLab5UI::CreateControls()
{
    if (!CreateStaticLabel("buildInfo", g_buildID, -1, CVector2(14.0f, 5.0f), CVector2(1030.0f, 24.0f)))
        return false;

    int frame = -1;
    int input = -1;
    int fitness = -1;
    int population = -1;
    if (!CreateFrame("mainFrame", -1, CVector2(12.0f, 34.0f), CVector2(1036.0f, 664.0f), &frame) ||
        !CreateGroup("inputGroup", "Параметры алгоритма", frame, CVector2(14.0f, 14.0f), CVector2(318.0f, 330.0f), &input) ||
        !CreateGroup("fitnessGroup", "Эволюция fitness", frame, CVector2(344.0f, 14.0f), CVector2(678.0f, 330.0f), &fitness) ||
        !CreateGroup("populationGroup", "Просмотр поколения", frame, CVector2(14.0f, 354.0f), CVector2(1008.0f, 296.0f), &population))
        return false;

    const char* names[] = {"Популяция (N)", "Кроссовер (pc)", "Мутация (pm)", "Поколения (G)", "Зерно ГСЧ (seed)"};
    const float minValues[] = {2.0f, 0.0f, 0.0f, 30.0f, 0.0f};
    const float maxValues[] = {20.0f, 1.0f, 1.0f, float(MAX_GUI_GENERATIONS), float(MAX_GUI_SEED)};
    const float values[] = {float(m_params.populationSize), float(m_params.crossoverProbability), float(m_params.mutationProbability), float(m_params.generationCount), float(m_params.seed)};
    const float steps[] = {1.0f, 0.01f, 0.01f, 1.0f, 1.0f};

    for (int i = 0; i < SLOT_COUNT; ++i)
    {
        const float y = 8.0f + i * 46.0f;
        char titleID[64], valueID[64], sliderID[64];
        std::snprintf(titleID, sizeof(titleID), "paramTitle%d", i);
        std::snprintf(valueID, sizeof(valueID), "paramValue%d", i);
        std::snprintf(sliderID, sizeof(sliderID), "paramSlider%d", i);
        if (!CreateStaticLabel(titleID, names[i], input, CVector2(12.0f, y), CVector2(200.0f, 22.0f)) ||
            !CreateDynamicLabel(valueID, "-", input, CVector2(222.0f, y), CVector2(80.0f, 22.0f), m_values[i]) ||
            !CreateSlider(sliderID, input, CVector2(12.0f, y + 23.0f), minValues[i], maxValues[i], values[i], steps[i], static_cast<EInputSlot>(i)))
            return false;
    }

    if (!CreateButton("runButton", "Запустить эксперимент", input, CVector2(12.0f, 240.0f), CVector2(282.0f, 26.0f), OnRunPressed) ||
        !CreateButton("singleGraph", "Один", input, CVector2(12.0f, 270.0f), CVector2(78.0f, 23.0f), OnSingleGraphPressed) ||
        !CreateButton("compareGraph", "Сравнить", input, CVector2(96.0f, 270.0f), CVector2(100.0f, 23.0f), OnCompareGraphPressed) ||
        !CreateButton("exportResults", "Экспорт", input, CVector2(202.0f, 270.0f), CVector2(92.0f, 23.0f), OnExportPressed) ||
        !CreateDynamicLabel("bestResult", "Нет результата", fitness, CVector2(14.0f, 6.0f), CVector2(640.0f, 26.0f), m_best) ||
        !CreateDynamicLabel("runStatus", "Готово", fitness, CVector2(14.0f, 35.0f), CVector2(640.0f, 24.0f), m_status) ||
        !CreateGraph(fitness))
        return false;

    if (!CreateButton("prevGeneration", "Назад", population, CVector2(12.0f, 3.0f), CVector2(105.0f, 24.0f), OnPreviousPressed) ||
        !CreateButton("nextGeneration", "Вперёд", population, CVector2(125.0f, 3.0f), CVector2(105.0f, 24.0f), OnNextPressed) ||
        !CreateDynamicLabel("generationLabel", "Поколение —", population, CVector2(242.0f, 3.0f), CVector2(180.0f, 24.0f), m_generation) ||
        !CreateDynamicLabel("generationStats", "-", population, CVector2(425.0f, 3.0f), CVector2(560.0f, 24.0f), m_stats))
        return false;

    return CreateGenerationPanels(population);
}

bool CLab5UI::CreateGenerationPanels(int parentIndex)
{
    if (!CreateButton("showIndividuals", "Особи", parentIndex, CVector2(12.0f, 29.0f), CVector2(140.0f, 24.0f), OnPopulationPressed) ||
        !CreateButton("showReproduction", "Размножение", parentIndex, CVector2(160.0f, 29.0f), CVector2(150.0f, 24.0f), OnReproductionPressed) ||
        !CreateButton("showExperiments", "Эксперименты", parentIndex, CVector2(318.0f, 29.0f), CVector2(150.0f, 24.0f), OnExperimentsPressed) ||
        !CreateButton("prevExperiment", "< Эксп.", parentIndex, CVector2(490.0f, 29.0f), CVector2(90.0f, 24.0f), OnPreviousExperimentPressed) ||
        !CreateButton("nextExperiment", "Эксп. >", parentIndex, CVector2(588.0f, 29.0f), CVector2(90.0f, 24.0f), OnNextExperimentPressed) ||
        !CreateDynamicLabel("experimentSelection", "Эксперимент -", parentIndex, CVector2(690.0f, 29.0f), CVector2(286.0f, 24.0f), m_experimentSelection))
        return false;

    int population = -1;
    int reproduction = -1;
    int experiments = -1;
    if (!CreateFrame("populationPanel", parentIndex, CVector2(10.0f, 58.0f), CVector2(974.0f, 200.0f), &population) ||
        !CreateFrame("reproductionPanel", parentIndex, CVector2(10.0f, 58.0f), CVector2(974.0f, 200.0f), &reproduction) ||
        !CreateFrame("experimentPanel", parentIndex, CVector2(10.0f, 58.0f), CVector2(974.0f, 200.0f), &experiments))
        return false;

    for (uint i = 0; i < 2; ++i)
    {
        char id[64];
        std::snprintf(id, sizeof(id), "popHeader%u", i);
        if (!CreateStaticLabel(id, "#   Хромосома   b          x               Fitness", population, CVector2(8.0f + i * 480.0f, 2.0f), CVector2(464.0f, 18.0f)))
            return false;
    }

    for (uint i = 0; i < ROW_COUNT; ++i)
    {
        char id[64];
        std::snprintf(id, sizeof(id), "popRow%u", i);
        const float x = 8.0f + (i / 10) * 480.0f;
        const float y = 21.0f + (i % 10) * 17.0f;
        if (!CreateDynamicLabel(id, " ", population, CVector2(x, y), CVector2(464.0f, 17.0f), m_rows[i]))
            return false;
    }

    if (!CreateButton("prevPair", "< Пара", reproduction, CVector2(8.0f, 4.0f), CVector2(90.0f, 22.0f), OnPreviousPairPressed) ||
        !CreateButton("nextPair", "Пара >", reproduction, CVector2(106.0f, 4.0f), CVector2(90.0f, 22.0f), OnNextPairPressed) ||
        !CreateDynamicLabel("pairTitle", "Нет данных", reproduction, CVector2(208.0f, 4.0f), CVector2(744.0f, 22.0f), m_pairTitle) ||
        !CreateDynamicLabel("parent1", " ", reproduction, CVector2(12.0f, 30.0f), CVector2(940.0f, 22.0f), m_parentRows[0]) ||
        !CreateDynamicLabel("parent2", " ", reproduction, CVector2(12.0f, 53.0f), CVector2(940.0f, 22.0f), m_parentRows[1]) ||
        !CreateDynamicLabel("crossoverInfo", " ", reproduction, CVector2(12.0f, 76.0f), CVector2(940.0f, 22.0f), m_crossover))
        return false;

    for (uint i = 0; i < 2; ++i)
    {
        char childID[64], mutationID[64];
        std::snprintf(childID, sizeof(childID), "child%u", i);
        std::snprintf(mutationID, sizeof(mutationID), "mutation%u", i);
        const float y = 100.0f + i * 46.0f;
        if (!CreateDynamicLabel(childID, " ", reproduction, CVector2(12.0f, y), CVector2(940.0f, 22.0f), m_childRows[i]) ||
            !CreateDynamicLabel(mutationID, " ", reproduction, CVector2(30.0f, y + 22.0f), CVector2(922.0f, 22.0f), m_mutationRows[i]))
            return false;
    }

    if (!CreateStaticLabel("historyHint", "Выберите эксперимент кнопками < Эксп. и Эксп. >. Звёздочка обозначает выбранный результат.", experiments, CVector2(8.0f, 3.0f), CVector2(944.0f, 22.0f)))
        return false;

    for (uint i = 0; i < EXPERIMENT_ROW_COUNT; ++i)
    {
        char id[64];
        std::snprintf(id, sizeof(id), "experimentRow%u", i);
        if (!CreateDynamicLabel(id, " ", experiments, CVector2(8.0f, 28.0f + i * 20.0f), CVector2(944.0f, 20.0f), m_experimentRows[i]))
            return false;
    }

    if (m_context->GetControlProxy(population, m_populationPanel.ReleaseAndGetAddressOf()) != GUI_ERR_OK || !m_populationPanel.Get() ||
        m_context->GetControlProxy(reproduction, m_reproductionPanel.ReleaseAndGetAddressOf()) != GUI_ERR_OK || !m_reproductionPanel.Get() ||
        m_context->GetControlProxy(experiments, m_experimentPanel.ReleaseAndGetAddressOf()) != GUI_ERR_OK || !m_experimentPanel.Get())
        return false;

    ShowPanel(EGenerationPanel::Population);
    return true;
}

void CLab5UI::SetText(SText& destination, const char* text)
{
    if (destination.string.Get())
        destination.string->SetText(text, &m_textStyle);
}

void CLab5UI::UpdateParameterLabels()
{
    char text[64];
    std::snprintf(text, sizeof(text), "%u", m_params.populationSize);
    SetText(m_values[SLOT_POPULATION], text);
    std::snprintf(text, sizeof(text), "%.2f", m_params.crossoverProbability);
    SetText(m_values[SLOT_CROSSOVER], text);
    std::snprintf(text, sizeof(text), "%.2f", m_params.mutationProbability);
    SetText(m_values[SLOT_MUTATION], text);
    std::snprintf(text, sizeof(text), "%u", m_params.generationCount);
    SetText(m_values[SLOT_GENERATIONS], text);
    std::snprintf(text, sizeof(text), "%u", static_cast<uint>(m_params.seed));
    SetText(m_values[SLOT_SEED], text);
}

ERRCODE CLab5UI::OnSliderChanged(int controlIndex, float oldValue, float newValue, void* userData)
{
    (void)oldValue;
    if (!g_activeUI || !userData)
        return GUI_ERR_INVALID_ARG;

    const int slot = *static_cast<const int*>(userData);
    if (slot < 0 || slot >= SLOT_COUNT || controlIndex != g_activeUI->m_sliders[slot])
        return GUI_ERR_INVALID_ARG;

    SGeneticAlgorithmParams& params = g_activeUI->m_params;
    switch (slot)
    {
        case SLOT_POPULATION: params.populationSize = static_cast<uint>(std::lround(newValue)); break;
        case SLOT_CROSSOVER: params.crossoverProbability = std::round(double(newValue) * 100.0) / 100.0; break;
        case SLOT_MUTATION: params.mutationProbability = std::round(double(newValue) * 100.0) / 100.0; break;
        case SLOT_GENERATIONS: params.generationCount = static_cast<uint>(std::lround(newValue)); break;
        case SLOT_SEED: params.seed = static_cast<uint32>(std::lround(newValue)); break;
        default: return GUI_ERR_INVALID_ARG;
    }

    g_activeUI->UpdateParameterLabels();
    g_activeUI->SetText(g_activeUI->m_status, "Параметры изменены. Показан предыдущий эксперимент.");
    return GUI_ERR_OK;
}

ERRCODE CLab5UI::OnRunPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->m_runRequested = true;
    return GUI_ERR_OK;
}

ERRCODE CLab5UI::OnPreviousPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->MoveGeneration(-1);
    return GUI_ERR_OK;
}

ERRCODE CLab5UI::OnNextPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->MoveGeneration(1);
    return GUI_ERR_OK;
}

void CLab5UI::MoveGeneration(int delta)
{
    if (!m_graphView.result || m_graphView.result->status != EGeneticStatus::Success)
        return;
    const int current = static_cast<int>(m_graphView.selectedGeneration);
    const int next = current + delta;
    if (next < 0 || next >= static_cast<int>(m_graphView.result->generations.Size()))
        return;
    m_graphView.selectedGeneration = static_cast<uint>(next);
    m_selectedPair = 0;
    UpdatePopulation();
    UpdateReproduction();
}

ERRCODE CLab5UI::OnPopulationPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->ShowPanel(EGenerationPanel::Population);
    return GUI_ERR_OK;
}

ERRCODE CLab5UI::OnReproductionPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->ShowPanel(EGenerationPanel::Reproduction);
    return GUI_ERR_OK;
}

ERRCODE CLab5UI::OnPreviousPairPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->MovePair(-1);
    return GUI_ERR_OK;
}

ERRCODE CLab5UI::OnNextPairPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->MovePair(1);
    return GUI_ERR_OK;
}

ERRCODE CLab5UI::OnExperimentsPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->ShowPanel(EGenerationPanel::Experiments);
    return GUI_ERR_OK;
}

ERRCODE CLab5UI::OnPreviousExperimentPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->MoveExperiment(-1);
    return GUI_ERR_OK;
}

ERRCODE CLab5UI::OnNextExperimentPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->MoveExperiment(1);
    return GUI_ERR_OK;
}

void CLab5UI::ShowPanel(EGenerationPanel panel)
{
    IGUIControlProxy* panels[] = {m_populationPanel.Get(), m_reproductionPanel.Get(), m_experimentPanel.Get()};
    for (uint i = 0; i < 3; ++i)
    {
        if (!panels[i])
            continue;
        const dword state = panels[i]->GetState();
        panels[i]->SetState(i == static_cast<uint>(panel) ? state | GUI_STATE_VISIBLE : state & ~GUI_STATE_VISIBLE);
    }

    if (panel == EGenerationPanel::Reproduction)
        UpdateReproduction();
    else if (panel == EGenerationPanel::Experiments)
        UpdateExperimentHistory();
}

void CLab5UI::MoveExperiment(int delta)
{
    if (!m_experiments)
        return;
    const int next = static_cast<int>(m_selectedExperiment) + delta;
    if (next >= 0 && static_cast<uint>(next) < m_experiments->GetCount())
        SelectExperiment(static_cast<uint>(next));
}

void CLab5UI::SelectExperiment(uint index)
{
    if (!m_experiments)
        return;
    const SExperimentResult* result = m_experiments->GetResult(index);
    if (!result)
        return;

    m_selectedExperiment = index;
    SetResult(result);
    UpdateExperimentHistory();
}

void CLab5UI::UpdateExperimentHistory()
{
    const uint count = m_experiments ? m_experiments->GetCount() : 0;
    char text[256];

    if (count)
    {
        std::snprintf(text, sizeof(text), "Эксперимент %u / %u", m_selectedExperiment + 1, count);
        SetText(m_experimentSelection, text);
    }
    else
        SetText(m_experimentSelection, "Эксперимент -");

    const uint first = (m_selectedExperiment / EXPERIMENT_ROW_COUNT) * EXPERIMENT_ROW_COUNT;
    for (uint i = 0; i < EXPERIMENT_ROW_COUNT; ++i)
    {
        const uint index = first + i;
        const SExperimentResult* result = index < count ? m_experiments->GetResult(index) : nullptr;
        if (!result)
        {
            SetText(m_experimentRows[i], " ");
            continue;
        }

        const SGeneticAlgorithmParams& params = result->params;
        const SGenerationStats& stats = result->generations.Back().stats;
        const Stdlib::String bits = ChromosomeToString(result->bestIndividual.chromosome);
        std::snprintf(text, sizeof(text), "%s #%u  N=%u pc=%.2f pm=%.2f G=%u seed=%u | %s f=%.6f пок.%u | итог: макс. %.4f сред. %.4f", index == m_selectedExperiment ? "*" : " ", index + 1, params.populationSize, params.crossoverProbability, params.mutationProbability, params.generationCount, params.seed, bits.CStr(), result->bestIndividual.fitness, result->bestGeneration, stats.maxFitness, stats.avgFitness);
        SetText(m_experimentRows[i], text);
    }
}

ERRCODE CLab5UI::OnSingleGraphPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->m_graphView.comparison = false;
    g_activeUI->UpdateGraphMode();
    return GUI_ERR_OK;
}

ERRCODE CLab5UI::OnCompareGraphPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->m_graphView.comparison = true;
    g_activeUI->UpdateGraphMode();
    return GUI_ERR_OK;
}

ERRCODE CLab5UI::OnExportPressed()
{
    if (!g_activeUI)
        return GUI_ERR_INVALID_ARG;
    g_activeUI->ExportExperiments();
    return GUI_ERR_OK;
}

void CLab5UI::UpdateGraphMode()
{
    char text[256];
    if (!m_graphView.comparison)
    {
        const SExperimentResult* result = m_graphView.result;
        std::snprintf(text, sizeof(text), "%u", result ? result->params.generationCount : 0u);
        SetText(m_graphEnd, text);
        if (result)
        {
            const SGeneticIndividual& best = result->bestIndividual;
            const Stdlib::String bits = ChromosomeToString(best.chromosome);
            std::snprintf(text, sizeof(text), "Лучший: %s   x = %.6f   f(x) = %.6f   Пок. %u", bits.CStr(), best.x, best.fitness, result->bestGeneration);
            SetText(m_best, text);
        }
        else
            SetText(m_best, "Нет результата");
        return;
    }

    const uint count = m_experiments ? m_experiments->GetCount() : 0;
    m_graphView.comparisonFirst = (m_selectedExperiment / 4) * 4;
    const uint remaining = count > m_graphView.comparisonFirst ? count - m_graphView.comparisonFirst : 0;
    m_graphView.comparisonCount = remaining < 4 ? remaining : 4;
    m_graphView.comparisonGenerations = 0;

    for (uint i = 0; i < m_graphView.comparisonCount; ++i)
    {
        const uint index = m_graphView.comparisonFirst + i;
        const SExperimentResult* result = m_experiments->GetResult(index);
        if (result->params.generationCount > m_graphView.comparisonGenerations)
            m_graphView.comparisonGenerations = result->params.generationCount;
        std::snprintf(text, sizeof(text), "#%u N=%u", index + 1, result->params.populationSize);
        SetText(m_comparisonLegend[i], text);
    }

    std::snprintf(text, sizeof(text), "%u", m_graphView.comparisonGenerations);
    SetText(m_graphEnd, text);

    if (m_graphView.comparisonCount)
    {
        std::snprintf(text, sizeof(text), "Сравнение: максимум fitness | эксперименты %u-%u", m_graphView.comparisonFirst + 1, m_graphView.comparisonFirst + m_graphView.comparisonCount);
        SetText(m_best, text);
    }
    else
        SetText(m_best, "Нет экспериментов для сравнения");
}

void CLab5UI::ExportExperiments()
{
    if (!m_experiments || m_experiments->GetCount() == 0)
    {
        SetText(m_status, "Нет результатов для экспорта.");
        return;
    }

    Stdlib::String directory;
    const bool success = ExportExperimentHistory(*m_experiments, directory);
    char text[256];
    if (success)
        std::snprintf(text, sizeof(text), "Экспорт завершён: %s (%u экспериментов)", directory.CStr(), m_experiments->GetCount());
    else if (!directory.Empty())
        std::snprintf(text, sizeof(text), "Ошибка экспорта. Возможны неполные файлы: %s", directory.CStr());
    else
        std::snprintf(text, sizeof(text), "%s", "Ошибка экспорта: не удалось создать каталог.");
    SetText(m_status, text);
}

void CLab5UI::DetachExperimentView()
{
    m_graphView.result = nullptr;
}

void CLab5UI::OnExperimentCompleted(EGeneticStatus status)
{
    const uint count = m_experiments ? m_experiments->GetCount() : 0;
    if (status == EGeneticStatus::Success && count)
        SelectExperiment(count - 1);
    else
    {
        if (count)
            SelectExperiment(m_selectedExperiment);
        else
            SetResult(nullptr);
        SetText(m_status, "Ошибка запуска. Предыдущие результаты сохранены.");
    }
}

void CLab5UI::MovePair(int delta)
{
    const SExperimentResult* result = m_graphView.result;
    const uint generationIndex = m_graphView.selectedGeneration;
    if (!result || result->status != EGeneticStatus::Success || generationIndex == 0 || generationIndex >= result->generations.Size())
        return;

    const SGeneration& generation = result->generations[generationIndex];
    const int next = static_cast<int>(m_selectedPair) + delta;
    if (next < 0 || next >= static_cast<int>(generation.reproduction.Size()))
        return;

    m_selectedPair = static_cast<uint>(next);
    UpdateReproduction();
}

void CLab5UI::UpdateReproduction()
{
    const SExperimentResult* result = m_graphView.result;
    const uint generationIndex = m_graphView.selectedGeneration;
    const bool valid = result && result->status == EGeneticStatus::Success && generationIndex < result->generations.Size();

    if (!valid || generationIndex == 0 || result->generations[generationIndex].reproduction.Empty())
    {
        SetText(m_pairTitle, valid && generationIndex == 0 ? "Начальная популяция: хромосомы созданы случайно." : "Нет данных о размножении.");
        SetText(m_crossover, " ");
        for (uint i = 0; i < 2; ++i)
        {
            SetText(m_parentRows[i], " ");
            SetText(m_childRows[i], " ");
            SetText(m_mutationRows[i], " ");
        }
        return;
    }

    const SGeneration& generation = result->generations[generationIndex];
    const SGeneration& previous = result->generations[generationIndex - 1];
    if (m_selectedPair >= generation.reproduction.Size())
        m_selectedPair = 0;
    const SReproduction& record = generation.reproduction[m_selectedPair];
    char text[384];

    std::snprintf(text, sizeof(text), "Пара %u / %u | Переход: поколение %u -> %u", m_selectedPair + 1, generation.reproduction.Size(), previous.index, generation.index);
    SetText(m_pairTitle, text);

    for (uint i = 0; i < 2; ++i)
    {
        const SParentSelection& selection = record.parents[i];
        const SGeneticIndividual& first = previous.population[selection.firstCandidate];
        const SGeneticIndividual& second = previous.population[selection.secondCandidate];
        const SGeneticIndividual& parent = previous.population[selection.selectedIndex];
        const Stdlib::String bits = ChromosomeToString(parent.chromosome);
        std::snprintf(text, sizeof(text), "Родитель %u: турнир #%u (%.6f) и #%u (%.6f) | выбран #%u: %s, f(x)=%.6f", i + 1, selection.firstCandidate + 1, first.fitness, selection.secondCandidate + 1, second.fitness, selection.selectedIndex + 1, bits.CStr(), parent.fitness);
        SetText(m_parentRows[i], text);
    }

    if (record.crossoverPoint)
    {
        char parents[2][g_chromosomeLength + 2]{};
        for (uint i = 0; i < 2; ++i)
        {
            const Chromosome chromosome = previous.population[record.parents[i].selectedIndex].chromosome;
            uint pos = 0;
            for (uint bit = 0; bit < g_chromosomeLength; ++bit)
            {
                if (bit == record.crossoverPoint)
                    parents[i][pos++] = '|';
                parents[i][pos++] = (chromosome & (1u << (g_chromosomeLength - 1 - bit))) ? '1' : '0';
            }
        }
        std::snprintf(text, sizeof(text), "Кроссовер: выполнен, точка %u (слева) | %s + %s", record.crossoverPoint, parents[0], parents[1]);
        SetText(m_crossover, text);
    }
    else
        SetText(m_crossover, "Кроссовер: пропущен. Потомки копируют хромосомы родителей до мутации.");

    for (uint i = 0; i < 2; ++i)
    {
        if (i >= record.childCount)
        {
            SetText(m_childRows[i], "Второй потомок не включён в популяцию (нечётное N).");
            SetText(m_mutationRows[i], " ");
            continue;
        }

        const SOffspring& child = record.children[i];
        const uint index = record.firstChildIndex + i;
        const SGeneticIndividual& individual = generation.population[index];
        const Stdlib::String before = ChromosomeToString(child.beforeMutation);
        const Stdlib::String after = ChromosomeToString(child.chromosome);
        const Stdlib::String mask = ChromosomeToString(child.mutationMask);
        std::snprintf(text, sizeof(text), "Потомок #%u: %s -> %s | x=%.6f, f(x)=%.6f", index + 1, before.CStr(), after.CStr(), individual.x, individual.fitness);
        SetText(m_childRows[i], text);

        if (!child.mutationMask)
        {
            SetText(m_mutationRows[i], "Мутация: нет.");
            continue;
        }

        Stdlib::String mutations("Мутации: ");
        for (uint bit = 0; bit < g_chromosomeLength; ++bit)
        {
            const uint bitMask = 1u << (g_chromosomeLength - 1 - bit);
            if (!(child.mutationMask & bitMask))
                continue;
            std::snprintf(text, sizeof(text), "бит %u: %d->%d; ", bit + 1, (child.beforeMutation & bitMask) ? 1 : 0, (child.chromosome & bitMask) ? 1 : 0);
            mutations.Append(text);
        }
        mutations.Append("маска: ");
        mutations.Append(mask);
        SetText(m_mutationRows[i], mutations.CStr());
    }
}

void CLab5UI::UpdatePopulation()
{
    const SExperimentResult* result = m_graphView.result;
    const bool valid = result && result->status == EGeneticStatus::Success && m_graphView.selectedGeneration < result->generations.Size();
    const SGeneration* generation = valid ? &result->generations[m_graphView.selectedGeneration] : nullptr;
    char text[192];

    if (generation)
    {
        std::snprintf(text, sizeof(text), "Поколение %u / %u", generation->index, result->params.generationCount);
        SetText(m_generation, text);
        const SGenerationStats& stats = generation->stats;
        std::snprintf(text, sizeof(text), "Мин %.4f   Сред %.4f   Макс %.4f   Уник. %u", stats.minFitness, stats.avgFitness, stats.maxFitness, stats.uniqueCount);
        SetText(m_stats, text);
    }
    else
    {
        SetText(m_generation, "Поколение —");
        SetText(m_stats, "-");
    }

    for (uint i = 0; i < ROW_COUNT; ++i)
    {
        if (generation && i < generation->population.Size())
        {
            const SGeneticIndividual& item = generation->population[i];
            const Stdlib::String bits = ChromosomeToString(item.chromosome);
            std::snprintf(text, sizeof(text), "%2u.   %s       %2u       %.6f      %.6f%s", i + 1, bits.CStr(), static_cast<uint>(item.chromosome), item.x, item.fitness, i == generation->stats.bestIndex ? "  *" : "");
            SetText(m_rows[i], text);
        }
        else
            SetText(m_rows[i], " ");
    }
}

void CLab5UI::SetResult(const SExperimentResult* result)
{
    m_graphView.result = result;
    m_graphView.selectedGeneration = 0;
    m_selectedPair = 0;

    if (!result || result->status != EGeneticStatus::Success)
    {
        SetText(m_best, "Нет корректного результата");
        SetText(m_status, "Ошибка эксперимента.");
        UpdatePopulation();
        UpdateReproduction();
        UpdateGraphMode();
        return;
    }

    m_graphView.selectedGeneration = result->bestGeneration;
    const SGeneticIndividual& best = result->bestIndividual;
    const Stdlib::String bits = ChromosomeToString(best.chromosome);
    char text[192];
    std::snprintf(text, sizeof(text), "Лучший: %s   x = %.6f   f(x) = %.6f   Пок. %u", bits.CStr(), best.x, best.fitness, result->bestGeneration);
    SetText(m_best, text);
    const SGeneticAlgorithmParams& p = result->params;
    std::snprintf(text, sizeof(text), "Результат: N=%u   pc=%.2f   pm=%.2f   G=%u   seed=%u", p.populationSize, p.crossoverProbability, p.mutationProbability, p.generationCount, static_cast<uint>(p.seed));
    SetText(m_status, text);
    std::snprintf(text, sizeof(text), "%u", p.generationCount);
    SetText(m_graphEnd, text);
    UpdatePopulation();
    UpdateReproduction();
    UpdateGraphMode();
}

bool CLab5UI::Initialize(IGUIRenderStrategy* renderer, float width, float height, const CExperimentManager* experiments)
{
    if (!renderer || !experiments || g_activeUI)
        return false;

    const qword mask = GUI_REG_STD_CONTROL_SYS_FRAME | GUI_REG_STD_CONTROL_SYS_BUTTON | GUI_REG_STD_CONTROL_SYS_LABEL | GUI_REG_STD_CONTROL_SYS_SLIDER | GUI_REG_STD_CONTROL_SYS_GROUPBOX;
    if (CreateGUIContext(mask, m_context.ReleaseAndGetAddressOf()) != GUI_ERR_OK || !m_context.Get())
        return false;

    g_activeUI = this;
    m_experiments = experiments;
    m_graphView.experiments = experiments;
    if (!LoadFonts() || m_context->CreateStringTable("lab5_strings", m_stringTable.ReleaseAndGetAddressOf()) != GUI_ERR_OK)
    {
        Shutdown();
        return false;
    }

    m_textStyle.m_fontTextureSlot = 0;
    m_textStyle.m_fontChannel = 0;
    m_textStyle.m_color = CColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
    if (m_context->SetActiveStringTable(m_stringTable.Get()) != GUI_ERR_OK || m_graphSystem.Register(m_context.Get()) != GUI_ERR_OK || !CreateControls())
    {
        Shutdown();
        return false;
    }

    m_context->SetColorTheme(GUI_STD_COLOR_THEME_DARK);
    m_context->SetRenderStrategy(renderer);
    Resize(width, height);
    UpdateParameterLabels();
    m_runRequested = true;
    return true;
}

void CLab5UI::Resize(float width, float height)
{
    if (!m_context.Get() || width <= 0.0f || height <= 0.0f)
        return;
    m_context->SetScreenResolution(width, height);
    m_context->SetViewport(GUI_VIEWPORT(0.0f, 0.0f, width, height));
}

void CLab5UI::Update(float deltaTime)
{
    if (m_context.Get())
        m_context->Update(deltaTime);
}

IGUIContext* CLab5UI::GetContext()
{
    return m_context.Get();
}

bool CLab5UI::ConsumeRunRequest()
{
    const bool requested = m_runRequested;
    m_runRequested = false;
    return requested;
}

const SGeneticAlgorithmParams& CLab5UI::GetParams() const
{
    return m_params;
}

void CLab5UI::Shutdown()
{
    if (g_activeUI == this)
        g_activeUI = nullptr;

    m_populationPanel.Reset();
    m_reproductionPanel.Reset();
    m_experimentPanel.Reset();
    m_context.Reset();
    for (int i = 0; i < SLOT_COUNT; ++i)
    {
        m_values[i].string.Reset();
        m_sliders[i] = -1;
    }
    for (SText& row : m_rows)
        row.string.Reset();
    m_best.string.Reset();
    m_status.string.Reset();
    m_generation.string.Reset();
    m_stats.string.Reset();
    m_graphEnd.string.Reset();
    for (SText& label : m_comparisonLegend)
        label.string.Reset();
    m_experimentSelection.string.Reset();
    for (SText& row : m_experimentRows)
        row.string.Reset();
    m_experiments = nullptr;
    m_selectedExperiment = 0;
    m_pairTitle.string.Reset();
    m_crossover.string.Reset();
    for (uint i = 0; i < 2; ++i)
    {
        m_parentRows[i].string.Reset();
        m_childRows[i].string.Reset();
        m_mutationRows[i].string.Reset();
    }
    m_selectedPair = 0;
    m_stringTable.Reset();
    m_fonts[0].Reset();
    m_fonts[1].Reset();
    m_graphView = {};
    m_runRequested = false;
}
