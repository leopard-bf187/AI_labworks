#include "FitnessGraph.h"

#include <cmath>
#include <new>

using namespace krystallic;
using namespace krystallic::GUI;
using namespace krystallic::SIMDMath;

namespace
{
    struct SGraphBinding
    {
        SFitnessGraphView* view = nullptr;
    };

    static const CColorRGBA g_seriesColors[4] =
    {
        CColorRGBA(1.0f, 0.49f, 0.32f, 1.0f),
        CColorRGBA(0.30f, 0.70f, 1.0f, 1.0f),
        CColorRGBA(0.42f, 0.91f, 0.53f, 1.0f),
        CColorRGBA(0.98f, 0.85f, 0.36f, 1.0f)
    };
    static const CColorRGBA g_axisColor(0.73f, 0.75f, 0.79f, 0.85f);
    static const CColorRGBA g_gridColor(0.55f, 0.57f, 0.60f, 0.30f);
    static const CColorRGBA g_markerColor(1.0f, 1.0f, 1.0f, 0.65f);

    static void DrawSegment(IGUIRenderContext* context, float x0, float y0, float x1, float y1, float thickness, const CColorRGBA& color)
    {
        const float dx = x1 - x0;
        const float dy = y1 - y0;
        const float length = std::sqrt(dx * dx + dy * dy);
        if (length <= 0.0001f)
            return;

        const float nx = -dy * thickness * 0.5f / length;
        const float ny = dx * thickness * 0.5f / length;
        Render::XYUV1C32DW2 vertices[4] =
        {
            {{x0 + nx, y0 + ny}, 0.0f, color, 0, 0},
            {{x1 + nx, y1 + ny}, 0.0f, color, 0, 0},
            {{x0 - nx, y0 - ny}, 0.0f, color, 0, 0},
            {{x1 - nx, y1 - ny}, 0.0f, color, 0, 0}
        };
        uint indices[6] = {0, 1, 2, 2, 1, 3};
        context->DrawGeometry(4, vertices, 6, indices);
    }

    static void DrawCaption(IGUIRenderContext* context, const GUI_TEXT_REF& text, const GUI_RECT& rect, const CColorRGBA& color, dword horizontalAlignment)
    {
        const dword drawFlags = GUI_STRING_DRAW_USE_CUSTOM_SIZE | GUI_STRING_DRAW_VERTICAL_ALIGN_CENTER | GUI_STRING_DRAW_OVERRIDE_STYLE_COLOR | horizontalAlignment;
        context->DrawString(text, rect, drawFlags, 11.0f, color);
    }

    static double GetFitness(const SGenerationStats& stats, uint series)
    {
        switch (series)
        {
            case 0: return stats.minFitness;
            case 1: return stats.avgFitness;
            case 2: return stats.maxFitness;
            default: return stats.bestSoFarFitness;
        }
    }

    // Variant 1 on the 16 encodable points fits the fixed range [0, 2].
    static float MapY(double value, float top, float bottom)
    {
        return bottom - static_cast<float>(value * 0.5) * (bottom - top);
    }
}

void CFitnessGraphSystem::ConstructData(uint startPos, uint count, void* controlArray)
{
    SGraphBinding* bindings = static_cast<SGraphBinding*>(controlArray);
    for (uint i = startPos; i < startPos + count; ++i)
        new (&bindings[i]) SGraphBinding{};
}

void CFitnessGraphSystem::DestructData(uint startPos, uint count, void* controlArray)
{
    SGraphBinding* bindings = static_cast<SGraphBinding*>(controlArray);
    for (uint i = startPos; i < startPos + count; ++i)
        bindings[i].~SGraphBinding();
}

ERRCODE CFitnessGraphSystem::Register(IGUIContext* context)
{
    if (!context)
        return GUI_ERR_INVALID_ARG;

    GUI_CONTROL_REGISTER_DATA registration{};
    registration.m_controlTypeID = CONTROL_TYPE;
    registration.m_controlSize = sizeof(SGraphBinding);
    registration.m_ctor = &ConstructData;
    registration.m_dtor = &DestructData;
    registration.m_system = this;
    return context->RegisterControl(&registration);
}

ERRCODE CFitnessGraphSystem::OnCreate(GUI_CONTROL_INITIAL_DATA* data, void* subtypeDescStructPtr, void* destStruct)
{
    if (!data || !subtypeDescStructPtr || !destStruct)
        return GUI_ERR_INVALID_ARG;

    const GUI_FITNESS_GRAPH_DESC* desc = static_cast<const GUI_FITNESS_GRAPH_DESC*>(subtypeDescStructPtr);
    if (!desc->view)
        return GUI_ERR_INVALID_ARG;

    static_cast<SGraphBinding*>(destStruct)->view = desc->view;
    return GUI_ERR_OK;
}

ERRCODE CFitnessGraphSystem::OnDestroy(void* subtypeControlData)
{
    if (subtypeControlData)
        static_cast<SGraphBinding*>(subtypeControlData)->view = nullptr;
    return GUI_ERR_OK;
}

ERRCODE CFitnessGraphSystem::OnEvent(const GUI_EVENT_DATA* evt, void* subtypeControlData)
{
    (void)evt;
    (void)subtypeControlData;
    return GUI_ERR_OK;
}

ERRCODE CFitnessGraphSystem::OnDraw(IGUIRenderContext* rndContext, void* subtypeControlData, GUI_RECT world, dword state, dword style, dword flags)
{
    (void)state;
    if (!rndContext || !subtypeControlData)
        return GUI_ERR_INVALID_ARG;

    const SFitnessGraphView* view = static_cast<const SGraphBinding*>(subtypeControlData)->view;
    if (!view)
        return GUI_ERR_INVALID_ARG;

    const float left = world.m_left + 42.0f;
    const float right = world.m_right - 20.0f;
    const float top = world.m_top + 12.0f;
    const float bottom = world.m_bottom - 46.0f;
    if (right - left <= 20.0f || bottom - top <= 20.0f)
        return GUI_ERR_OK;

    for (uint i = 0; i < 5; ++i)
    {
        const float y = MapY(i * 0.5, top, bottom);
        DrawSegment(rndContext, left, y, right, y, 0.75f, g_gridColor);
        DrawCaption(rndContext, view->yLabels[i], GUI_RECT(world.m_left, y - 8.0f, left - 5.0f, y + 8.0f), g_axisColor, GUI_STRING_DRAW_HORIZONTAL_ALIGN_RIGHT);
    }

    DrawSegment(rndContext, left, top, left, bottom, 1.0f, g_axisColor);
    DrawSegment(rndContext, left, bottom, right, bottom, 1.0f, g_axisColor);
    DrawCaption(rndContext, view->zeroLabel, GUI_RECT(left, bottom + 3.0f, left + 60.0f, bottom + 19.0f), g_axisColor, GUI_STRING_DRAW_HORIZONTAL_ALIGN_LEFT);
    DrawCaption(rndContext, view->endLabel, GUI_RECT(right - 80.0f, bottom + 3.0f, right, bottom + 19.0f), g_axisColor, GUI_STRING_DRAW_HORIZONTAL_ALIGN_RIGHT);

    if (view->comparison)
    {
        if (view->experiments && view->comparisonGenerations)
        {
            const float step = (right - left) / static_cast<float>(view->comparisonGenerations);
            for (uint series = 0; series < view->comparisonCount; ++series)
            {
                const SExperimentResult* result = view->experiments->GetResult(view->comparisonFirst + series);
                if (!result)
                    continue;
                const auto& generations = result->generations;
                for (uint i = 1; i < generations.Size(); ++i)
                {
                    const float x0 = left + step * static_cast<float>(i - 1);
                    const float x1 = left + step * static_cast<float>(i);
                    const float y0 = MapY(generations[i - 1].stats.maxFitness, top, bottom);
                    const float y1 = MapY(generations[i].stats.maxFitness, top, bottom);
                    // Different line widths make coincident curves easier to distinguish.
                    DrawSegment(rndContext, x0, y0, x1, y1, 4.5f - 0.9f * series, g_seriesColors[series]);
                }
            }
        }
    }
    else if (view->result && view->result->status == EGeneticStatus::Success && view->result->generations.Size() > 1)
    {
        const auto& generations = view->result->generations;
        const float step = (right - left) / static_cast<float>(generations.Size() - 1);
        const float selectedX = left + step * static_cast<float>(view->selectedGeneration);
        DrawSegment(rndContext, selectedX, top, selectedX, bottom, 1.0f, g_markerColor);

        // Draw best-so-far first so overlapping current maxima remain visible.
        const uint order[] = {3, 0, 1, 2};
        for (uint series : order)
        {
            for (uint i = 1; i < generations.Size(); ++i)
            {
                const float x0 = left + step * static_cast<float>(i - 1);
                const float x1 = left + step * static_cast<float>(i);
                const float y0 = MapY(GetFitness(generations[i - 1].stats, series), top, bottom);
                const float y1 = MapY(GetFitness(generations[i].stats, series), top, bottom);
                DrawSegment(rndContext, x0, y0, x1, y1, series == 3 ? 3.5f : 1.8f, g_seriesColors[series]);
            }
        }
    }

    const uint legendCount = view->comparison ? view->comparisonCount : 4;
    for (uint i = 0; i < legendCount; ++i)
    {
        const float x = left + i * (right - left) / 4.0f;
        const float y = world.m_bottom - 17.0f;
        rndContext->DrawSolidRect(GUI_RECT(x, y + 5.0f, x + 14.0f, y + 8.0f), g_seriesColors[i], flags, style);
        DrawCaption(rndContext, view->comparison ? view->comparisonLegend[i] : view->legend[i], GUI_RECT(x + 18.0f, y - 2.0f, x + (right - left) / 4.0f, y + 17.0f), g_axisColor, GUI_STRING_DRAW_HORIZONTAL_ALIGN_LEFT);
    }

    return GUI_ERR_OK;
}
