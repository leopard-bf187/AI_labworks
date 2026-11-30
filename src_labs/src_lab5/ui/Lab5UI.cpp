#include "Lab5UI.h"

#include <bitset>
#include <cmath>
#include <cstdio>

using namespace krystallic;
using namespace krystallic::GUI;
using namespace krystallic::GUI::STDUI;
using namespace krystallic::SIMDMath;

namespace
{
    CLab5UI* g_activeUI = nullptr;
    static constexpr float kMainFrameWidth = 2.0f;
    static constexpr dword kLeftLabel = GUI_STD_LABEL_ALIGN_LEFT | GUI_STD_LABEL_ALIGN_MIDDLE;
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
            std::fprintf(stderr, "AI_Lab5: font initialization failed: %s (error %u)\n", fonts[i].path, unsigned(result));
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
    frame.m_frameWidth = kMainFrameWidth;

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
    group.m_headerWidth = 190.0f;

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
    label.m_flags = kLeftLabel;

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
    const char* legend[] = {"Minimum", "Average", "Maximum", "Best so far"};
    char id[64];
    for (unsigned int i = 0; i < 5; ++i)
    {
        std::snprintf(id, sizeof(id), "fitnessY%u", i);
        if (!AddText(id, ticks[i], m_graphView.yLabels[i]))
            return false;
    }
    for (unsigned int i = 0; i < 4; ++i)
    {
        std::snprintf(id, sizeof(id), "fitnessLegend%u", i);
        if (!AddText(id, legend[i], m_graphView.legend[i]))
            return false;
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
        !CreateGroup("inputGroup", "Algorithm parameters", frame, CVector2(14.0f, 14.0f), CVector2(318.0f, 330.0f), &input) ||
        !CreateGroup("fitnessGroup", "Fitness evolution", frame, CVector2(344.0f, 14.0f), CVector2(678.0f, 330.0f), &fitness) ||
        !CreateGroup("populationGroup", "Population", frame, CVector2(14.0f, 354.0f), CVector2(1008.0f, 296.0f), &population))
        return false;

    const char* names[] = {"Population (N)", "Crossover (pc)", "Mutation (pm)", "Generations (G)", "Seed"};
    const float minValues[] = {2.0f, 0.0f, 0.0f, 30.0f, 0.0f};
    const float maxValues[] = {20.0f, 1.0f, 1.0f, float(MAX_GUI_GENERATIONS), float(MAX_GUI_SEED)};
    const float values[] = {float(m_params.populationSize), float(m_params.crossoverProbability), float(m_params.mutationProbability), float(m_params.generationCount), float(m_params.seed)};
    const float steps[] = {1.0f, 0.01f, 0.01f, 1.0f, 1.0f};

    for (int i = 0; i < SLOT_COUNT; ++i)
    {
        const float y = 8.0f + i * 49.0f;
        char titleID[64], valueID[64], sliderID[64];
        std::snprintf(titleID, sizeof(titleID), "paramTitle%d", i);
        std::snprintf(valueID, sizeof(valueID), "paramValue%d", i);
        std::snprintf(sliderID, sizeof(sliderID), "paramSlider%d", i);
        if (!CreateStaticLabel(titleID, names[i], input, CVector2(12.0f, y), CVector2(200.0f, 22.0f)) ||
            !CreateDynamicLabel(valueID, "-", input, CVector2(222.0f, y), CVector2(80.0f, 22.0f), m_values[i]) ||
            !CreateSlider(sliderID, input, CVector2(12.0f, y + 23.0f), minValues[i], maxValues[i], values[i], steps[i], static_cast<EInputSlot>(i)))
            return false;
    }

    if (!CreateButton("runButton", "Run experiment", input, CVector2(12.0f, 258.0f), CVector2(282.0f, 28.0f), OnRunPressed) ||
        !CreateDynamicLabel("bestResult", "No result", fitness, CVector2(14.0f, 6.0f), CVector2(640.0f, 26.0f), m_best) ||
        !CreateDynamicLabel("runStatus", "Ready", fitness, CVector2(14.0f, 35.0f), CVector2(640.0f, 24.0f), m_status) ||
        !CreateGraph(fitness))
        return false;

    if (!CreateButton("prevGeneration", "Previous", population, CVector2(12.0f, 3.0f), CVector2(105.0f, 24.0f), OnPreviousPressed) ||
        !CreateButton("nextGeneration", "Next", population, CVector2(125.0f, 3.0f), CVector2(105.0f, 24.0f), OnNextPressed) ||
        !CreateDynamicLabel("generationLabel", "Generation -", population, CVector2(242.0f, 3.0f), CVector2(180.0f, 24.0f), m_generation) ||
        !CreateDynamicLabel("generationStats", "-", population, CVector2(425.0f, 3.0f), CVector2(560.0f, 24.0f), m_stats))
        return false;

    for (unsigned int i = 0; i < 2; ++i)
    {
        char id[64];
        std::snprintf(id, sizeof(id), "popHeader%u", i);
        if (!CreateStaticLabel(id, "#   Chromosome   b          x               Fitness", population, CVector2(12.0f + i * 496.0f, 31.0f), CVector2(480.0f, 20.0f)))
            return false;
    }

    for (unsigned int i = 0; i < ROW_COUNT; ++i)
    {
        char id[64];
        std::snprintf(id, sizeof(id), "popRow%u", i);
        const float x = 12.0f + (i / 10) * 496.0f;
        const float y = 51.0f + (i % 10) * 20.0f;
        if (!CreateDynamicLabel(id, "-", population, CVector2(x, y), CVector2(480.0f, 20.0f), m_rows[i]))
            return false;
    }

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
    std::snprintf(text, sizeof(text), "%u", static_cast<unsigned int>(m_params.seed));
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
        case SLOT_POPULATION: params.populationSize = static_cast<unsigned int>(std::lround(newValue)); break;
        case SLOT_CROSSOVER: params.crossoverProbability = std::round(double(newValue) * 100.0) / 100.0; break;
        case SLOT_MUTATION: params.mutationProbability = std::round(double(newValue) * 100.0) / 100.0; break;
        case SLOT_GENERATIONS: params.generationCount = static_cast<unsigned int>(std::lround(newValue)); break;
        case SLOT_SEED: params.seed = static_cast<std::uint32_t>(std::lround(newValue)); break;
        default: return GUI_ERR_INVALID_ARG;
    }

    g_activeUI->UpdateParameterLabels();
    g_activeUI->SetText(g_activeUI->m_status, "Parameters changed. Graph shows the previous experiment.");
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
    if (next < 0 || next >= static_cast<int>(m_graphView.result->generations.size()))
        return;
    m_graphView.selectedGeneration = static_cast<unsigned int>(next);
    UpdatePopulation();
}

void CLab5UI::UpdatePopulation()
{
    const SExperimentResult* result = m_graphView.result;
    const bool valid = result && result->status == EGeneticStatus::Success && m_graphView.selectedGeneration < result->generations.size();
    const SGeneration* generation = valid ? &result->generations[m_graphView.selectedGeneration] : nullptr;
    char text[192];

    if (generation)
    {
        std::snprintf(text, sizeof(text), "Generation %u / %u", generation->index, result->params.generationCount);
        SetText(m_generation, text);
        const SGenerationStats& stats = generation->stats;
        std::snprintf(text, sizeof(text), "Min %.4f   Avg %.4f   Max %.4f   Unique %u", stats.minFitness, stats.avgFitness, stats.maxFitness, stats.uniqueCount);
        SetText(m_stats, text);
    }
    else
    {
        SetText(m_generation, "Generation -");
        SetText(m_stats, "-");
    }

    for (unsigned int i = 0; i < ROW_COUNT; ++i)
    {
        if (generation && i < generation->population.size())
        {
            const SGeneticIndividual& item = generation->population[i];
            const auto bits = std::bitset<kChromosomeLength>(item.chromosome).to_string();
            std::snprintf(text, sizeof(text), "%2u.   %s       %2u       %.6f      %.6f%s", i + 1, bits.c_str(), static_cast<unsigned int>(item.chromosome), item.x, item.fitness, i == generation->stats.bestIndex ? "  *" : "");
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

    if (!result || result->status != EGeneticStatus::Success)
    {
        SetText(m_best, "No valid result");
        SetText(m_status, "Experiment failed.");
        UpdatePopulation();
        return;
    }

    m_graphView.selectedGeneration = result->bestGeneration;
    const SGeneticIndividual& best = result->bestIndividual;
    const auto bits = std::bitset<kChromosomeLength>(best.chromosome).to_string();
    char text[192];
    std::snprintf(text, sizeof(text), "Best: %s   x = %.6f   f(x) = %.6f   Gen %u", bits.c_str(), best.x, best.fitness, result->bestGeneration);
    SetText(m_best, text);
    const SGeneticAlgorithmParams& p = result->params;
    std::snprintf(text, sizeof(text), "N=%u   pc=%.2f   pm=%.2f   G=%u   seed=%u", p.populationSize, p.crossoverProbability, p.mutationProbability, p.generationCount, static_cast<unsigned int>(p.seed));
    SetText(m_status, text);
    std::snprintf(text, sizeof(text), "%u", p.generationCount);
    SetText(m_graphEnd, text);
    UpdatePopulation();
}

bool CLab5UI::Initialize(IGUIRenderStrategy* renderer, float width, float height)
{
    if (!renderer || g_activeUI)
        return false;

    const qword mask = GUI_REG_STD_CONTROL_SYS_FRAME | GUI_REG_STD_CONTROL_SYS_BUTTON | GUI_REG_STD_CONTROL_SYS_LABEL | GUI_REG_STD_CONTROL_SYS_SLIDER | GUI_REG_STD_CONTROL_SYS_GROUPBOX;
    if (CreateGUIContext(mask, m_context.ReleaseAndGetAddressOf()) != GUI_ERR_OK || !m_context.Get())
        return false;

    g_activeUI = this;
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
    m_stringTable.Reset();
    m_fonts[0].Reset();
    m_fonts[1].Reset();
    m_graphView = {};
    m_runRequested = false;
}
