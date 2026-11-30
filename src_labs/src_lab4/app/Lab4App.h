#pragma once

#include "pch.h"
#include "platform.h"
#include "../../common/GUIPlatformInput.h"
#include "render/GUIRHI.h"
#include "ui/Lab4UI.h"
#include "weather/WeatherModel.h"

class CLab4App
{
private:
    struct CWindowCallback : public krystallic::Platform::IPlatformWindowCallback
    {
        krystallic::Platform::IPlatformManager* manager = nullptr;
        bool resizeRequested = true;

        void OnDestroy(const krystallic::Platform::SNativeHandle* window) override;
        void OnSize(const krystallic::Platform::SNativeHandle* window, uint32 width, uint32 height) override;
    };

    krystallic::RefCounted<krystallic::Platform::IPlatformManager> m_platform;
    krystallic::RefCounted<krystallic::Platform::IPlatformWindow> m_window;
    CGUIPlatformInput m_input;

    CWindowCallback m_windowCallback;
    CGUIRHIFrame m_frame;
    CGUIRHIStrategy m_renderer;
    CLab4UI m_ui;
    CWeatherModel m_weatherModel;

    void* m_nativeWindow = nullptr;
    uint32 m_width = 1060;
    uint32 m_height = 720;

    bool InitializePlatform();
    bool InitializeRenderer();
    bool InitializeInput();
    bool ResizeIfRequested();
    void Update(float deltaTime);
    bool Render();

public:
    CLab4App() = default;
    ~CLab4App();

    bool Initialize();
    int Run();
    void Shutdown();
};
