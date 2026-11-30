#include "Lab5App.h"

#include <cstdio>

#if defined(KRYSTALLIC_OS_WINNT)
#include <Windows.h>
#endif

using namespace krystallic;
using namespace krystallic::Platform;
using namespace krystallic::GUI;

void CLab5App::CWindowCallback::OnDestroy(const SNativeHandle* window)
{
    (void)window;
    if (manager)
        manager->RequestQuit(0);
}

void CLab5App::CWindowCallback::OnSize(const SNativeHandle* window, uint32 width, uint32 height)
{
    (void)window;
    (void)width;
    (void)height;
    // Win32 platform callbacks can report zero dimensions; query the client
    // area during the next frame rather than resizing inside the callback.
    resizeRequested = true;
}

CLab5App::~CLab5App()
{
    Shutdown();
}

bool CLab5App::InitializePlatform()
{
#if defined(KRYSTALLIC_OS_WINNT)
    SNativeHandle appHandle{GetModuleHandleW(nullptr), -1, NATIVE_HANDLE_APP_INSTANCE};
    if (CreatePlatformManager(Stdlib::g_stdlibDefaultAllocator, &appHandle, m_platform.ReleaseAndGetAddressOf()) != PLATFORM_ERR_OK)
        return false;

    m_windowCallback.manager = m_platform.Get();
    SPlatformWindowDesc desc{};
    desc.width = m_width;
    desc.height = m_height;
    desc.x = 80;
    desc.y = 60;
    desc.style.caption = 1;
    desc.style.sysmenu = 1;
    desc.style.resizable = 0;
    desc.style.visible = 1;
    desc.style.minimizeButton = 1;
    desc.style.maximizeButton = 0;
    desc.backgroundColor.mask = 0x200040;

    if (m_platform->CreateNativeWindow("ЛР №5 — Генетический алгоритм", &desc, &m_windowCallback, nullptr, m_window.ReleaseAndGetAddressOf()) != PLATFORM_ERR_OK)
        return false;

    SNativeHandle windowHandle{};
    if (m_window->GetNativeHandle(&windowHandle) != PLATFORM_ERR_OK || !windowHandle.ptr)
        return false;

    m_nativeWindow = windowHandle.ptr;
    return true;
#else
    std::fprintf(stderr, "AI_Lab5: данный графический модуль требует Windows.\n");
    return false;
#endif
}

bool CLab5App::InitializeRenderer()
{
    if (!m_frame.Initialize(m_platform.Get(), m_window.Get(), RHI_BACKEND_OPENGL, m_width, m_height))
        return false;

    m_renderer.Initialize(m_frame.Device(), m_frame.Context(), m_frame.Compiler(), RHI_BACKEND_OPENGL);
    return m_ui.Initialize(&m_renderer, float(m_width), float(m_height), &m_experiments);
}

bool CLab5App::InitializeInput()
{
    return m_input.Initialize(m_platform.Get(), m_ui.GetContext());
}

bool CLab5App::Initialize()
{
    if (!InitializePlatform() || !InitializeRenderer() || !InitializeInput())
    {
        std::fprintf(stderr, "AI_Lab5: ошибка инициализации приложения.\n");
        Shutdown();
        return false;
    }

    if (m_window->Show() != PLATFORM_ERR_OK)
    {
        Shutdown();
        return false;
    }
    return true;
}

bool CLab5App::ResizeIfRequested()
{
    if (!m_windowCallback.resizeRequested)
        return true;

    m_windowCallback.resizeRequested = false;
#if defined(KRYSTALLIC_OS_WINNT)
    RECT client{};
    if (!m_nativeWindow || !GetClientRect(static_cast<HWND>(m_nativeWindow), &client))
        return false;

    const uint32 width = uint32(client.right - client.left);
    const uint32 height = uint32(client.bottom - client.top);
    if (width == 0 || height == 0 || (width == m_width && height == m_height))
        return true;

    if (!m_frame.Resize(width, height))
        return false;

    m_width = width;
    m_height = height;
    m_ui.Resize(float(m_width), float(m_height));
#endif
    return true;
}

void CLab5App::Update(float deltaTime)
{
    m_input.Update(m_nativeWindow);

    if (m_input.IsKeyPressed(KEYCODE_ESCAPE))
        m_platform->RequestQuit(0);

    m_ui.Update(deltaTime);

    if (m_ui.ConsumeRunRequest())
    {
        // The manager's Vector may relocate its elements during insertion.
        m_ui.DetachExperimentView();
        const EGeneticStatus status = m_experiments.Run(m_ui.GetParams());
        m_ui.OnExperimentCompleted(status);
    }
}

bool CLab5App::Render()
{
    return m_frame.Present(m_ui.GetContext());
}

int CLab5App::Run()
{
    if (!m_platform.Get())
        return 1;

    RefCounted<IPlatformTimeManager> timeManager;
    if (m_platform->QueryTimeManager(timeManager.ReleaseAndGetAddressOf()) != PLATFORM_ERR_OK || !timeManager.Get())
        return 1;

    const Tick frequency = timeManager->GetPerformanceFrequency();
    if (frequency == 0)
        return 1;

    Tick previous = timeManager->GetPerformanceCounter();
    int exitCode = 0;

    while (m_platform->PollEvents())
    {
        if (!ResizeIfRequested())
        {
            std::fprintf(stderr, "AI_Lab5: ошибка изменения размера SwapChain.\n");
            exitCode = 1;
            break;
        }

        if (m_width == 0 || m_height == 0)
            continue;

        const Tick now = timeManager->GetPerformanceCounter();
        float deltaTime = static_cast<float>(static_cast<double>(now - previous) / static_cast<double>(frequency));
        previous = now;
        if (deltaTime > 0.1f)
            deltaTime = 0.1f;

        Update(deltaTime);
        if (!Render())
        {
            std::fprintf(stderr, "AI_Lab5: ошибка вывода кадра.\n");
            exitCode = 1;
            break;
        }
    }

    timeManager.Reset();
    Shutdown();
    return exitCode;
}

void CLab5App::Shutdown()
{
    m_input.Shutdown();

    m_ui.Shutdown();
    m_experiments.Clear();
    m_renderer.OnRenderDestroy();
    m_frame.Shutdown();
    m_window.Reset();
    m_windowCallback.manager = nullptr;
    m_platform.Reset();
    m_nativeWindow = nullptr;
}
