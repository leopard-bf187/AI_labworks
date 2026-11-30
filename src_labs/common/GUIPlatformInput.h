#pragma once

#include "pch.h"
#include "platform.h"
#include "gui.h"
#include "stdlib/std_Vector.h"

#include <cstdio>
#include <utility>

#if defined(KRYSTALLIC_OS_WINNT)
#include <Windows.h>
#endif

// A desktop GUI consumes the aggregate input of all physical devices.
class CGUIPlatformInput
{
private:
    krystallic::RefCounted<krystallic::Platform::IPlatformInputManager> m_manager;
    krystallic::RefCounted<krystallic::GUI::IGUIInputContext> m_context;
    krystallic::Stdlib::Vector<krystallic::RefCounted<krystallic::Platform::IMouse>> m_mice;
    krystallic::Stdlib::Vector<krystallic::RefCounted<krystallic::Platform::IKeyboard>> m_keyboards;
    krystallic::Platform::SKeyboardState m_keys{};
    krystallic::Platform::SKeyboardState m_previousKeys{};
    bool m_initialized = false;
    bool m_focused = false;

    void EnumerateDevices()
    {
        using namespace krystallic;
        using namespace krystallic::Platform;

        const uint mouseCount = m_manager->GetAvailableMouseCount();
        m_mice.Reserve(mouseCount);
        for (uint i = 0; i < mouseCount; ++i)
        {
            RefCounted<IMouse> mouse;
            if (m_manager->CreateMouse(i, mouse.ReleaseAndGetAddressOf()) == PLATFORM_ERR_OK && mouse.Get())
                m_mice.PushBack(std::move(mouse));
        }

        const uint keyboardCount = m_manager->GetAvailableKeyboardCount();
        m_keyboards.Reserve(keyboardCount);
        for (uint i = 0; i < keyboardCount; ++i)
        {
            RefCounted<IKeyboard> keyboard;
            if (m_manager->CreateKeyboard(i, keyboard.ReleaseAndGetAddressOf()) == PLATFORM_ERR_OK && keyboard.Get())
                m_keyboards.PushBack(std::move(keyboard));
        }

        std::printf("GUI input: mice %u/%u, keyboards %u/%u\n", m_mice.Size(), mouseCount, m_keyboards.Size(), keyboardCount);
    }

public:
    bool Initialize(krystallic::Platform::IPlatformManager* platform, krystallic::GUI::IGUIContext* gui)
    {
        using namespace krystallic::Platform;

        if (platform->QueryInputManager(m_manager.ReleaseAndGetAddressOf()) != PLATFORM_ERR_OK || !m_manager.Get())
            return false;

        if (m_manager->Initialize() != PLATFORM_ERR_OK)
            return false;

        m_initialized = true;
        EnumerateDevices();

        gui->GetInputContext(m_context.ReleaseAndGetAddressOf());
        return m_context.Get() != nullptr;
    }

    void Update(void* nativeWindow)
    {
        using namespace krystallic;
        using namespace krystallic::Platform;
        using namespace krystallic::GUI;

        if (!m_context.Get())
            return;

        const bool backendUpdated = m_manager->Update() == PLATFORM_ERR_OK;
        GUI_INPUT_STATE& state = m_context->m_state;
        const SIMDMath::CVector2 previousPos = state.m_mousePos;

        m_previousKeys = m_keys;
        m_keys.Clear();

        // Each frame starts with a clean snapshot. Lost devices cannot leave
        // a button or a key pressed, nor replay an old wheel delta.
        state.MakeNull();
        state.m_mousePos = previousPos;

#if defined(KRYSTALLIC_OS_WINNT)
        const HWND hwnd = static_cast<HWND>(nativeWindow);
        const bool focused = hwnd && GetForegroundWindow() == hwnd;

        POINT cursor{};
        if (hwnd && GetCursorPos(&cursor) && ScreenToClient(hwnd, &cursor))
        {
            state.m_mousePos = SIMDMath::CVector2(float(cursor.x), float(cursor.y));
            if (focused && m_focused)
                state.m_mouseDelta = state.m_mousePos - previousPos;
        }
#else
        (void)nativeWindow;
        const bool focused = true;
#endif

        if (focused)
        {
            if (backendUpdated)
            {
                dword buttons = 0;
                for (auto& mouse : m_mice)
                {
                    SMouseState mouseState{};
                    if (mouse->GetRawState(&mouseState) != PLATFORM_ERR_OK || !mouseState.connected)
                        continue;

                    buttons |= mouseState.buttons;
                    state.m_wheel += static_cast<float>(mouseState.wheelDelta);

#if !defined(KRYSTALLIC_OS_WINNT)
                    state.m_mouseDelta += SIMDMath::CVector2(float(mouseState.deltaX), float(mouseState.deltaY));
#endif
                }

                for (uint i = 0; i < MOUSE_BUTTON_COUNT_LIMIT; ++i)
                    state.m_mouseButton[i] = (buttons & (1u << i)) != 0;

                for (auto& keyboard : m_keyboards)
                {
                    SKeyboardState keyboardState{};
                    if (keyboard->GetRawState(&keyboardState) != PLATFORM_ERR_OK)
                        continue;

                    for (uint i = 0; i < INPUT_KEY_STATE_DWORD_COUNT; ++i)
                        m_keys.keys[i] |= keyboardState.keys[i];
                }

#if !defined(KRYSTALLIC_OS_WINNT)
                state.m_mousePos = previousPos + state.m_mouseDelta;
#endif
            }

#if defined(KRYSTALLIC_OS_WINNT)
            // Windows exposes one logical desktop cursor. Match its aggregate
            // button state, including touchpad clicks and newly attached mice.
            // GetAsyncKeyState reports physical left/right buttons, so honor
            // the user's swapped-button setting for GUI primary/secondary.
            const bool swapped = GetSystemMetrics(SM_SWAPBUTTON) != 0;
            state.m_mouseButton[MOUSE_BUTTON_LEFT] = (GetAsyncKeyState(swapped ? VK_RBUTTON : VK_LBUTTON) & 0x8000) != 0;
            state.m_mouseButton[MOUSE_BUTTON_RIGHT] = (GetAsyncKeyState(swapped ? VK_LBUTTON : VK_RBUTTON) & 0x8000) != 0;
            state.m_mouseButton[MOUSE_BUTTON_MIDDLE] = (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0;
            state.m_mouseButton[MOUSE_BUTTON_X1] = (GetAsyncKeyState(VK_XBUTTON1) & 0x8000) != 0;
            state.m_mouseButton[MOUSE_BUTTON_X2] = (GetAsyncKeyState(VK_XBUTTON2) & 0x8000) != 0;

            // Native fallback for application shortcuts and modifier keys.
            m_keys.SetKey(KEYCODE_ESCAPE, (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0);
            m_keys.SetKey(KEYCODE_F1, (GetAsyncKeyState(VK_F1) & 0x8000) != 0);
            m_keys.SetKey(KEYCODE_LSHIFT, (GetAsyncKeyState(VK_LSHIFT) & 0x8000) != 0);
            m_keys.SetKey(KEYCODE_RSHIFT, (GetAsyncKeyState(VK_RSHIFT) & 0x8000) != 0);
            m_keys.SetKey(KEYCODE_LCTRL, (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0);
            m_keys.SetKey(KEYCODE_RCTRL, (GetAsyncKeyState(VK_RCONTROL) & 0x8000) != 0);
            m_keys.SetKey(KEYCODE_LALT, (GetAsyncKeyState(VK_LMENU) & 0x8000) != 0);
            m_keys.SetKey(KEYCODE_RALT, (GetAsyncKeyState(VK_RMENU) & 0x8000) != 0);
            m_keys.SetKey(KEYCODE_LGUI, (GetAsyncKeyState(VK_LWIN) & 0x8000) != 0);
            m_keys.SetKey(KEYCODE_RGUI, (GetAsyncKeyState(VK_RWIN) & 0x8000) != 0);
#endif
        }

        for (uint i = 0; i < INPUT_KEY_STATE_CAPACITY; ++i)
            state.m_keys[i] = m_keys.IsKeyDown(i) ? 1 : 0;

        state.m_shift = m_keys.IsKeyDown(KEYCODE_LSHIFT) || m_keys.IsKeyDown(KEYCODE_RSHIFT);
        state.m_ctrl = m_keys.IsKeyDown(KEYCODE_LCTRL) || m_keys.IsKeyDown(KEYCODE_RCTRL);
        state.m_alt = m_keys.IsKeyDown(KEYCODE_LALT) || m_keys.IsKeyDown(KEYCODE_RALT);
        state.m_super = m_keys.IsKeyDown(KEYCODE_LGUI) || m_keys.IsKeyDown(KEYCODE_RGUI);
        m_focused = focused;
        m_context->CommitState();
    }

    bool IsKeyPressed(uint key) const
    {
        return m_keys.IsKeyDown(key) && !m_previousKeys.IsKeyDown(key);
    }

    void Shutdown()
    {
        m_context.Reset();
        m_mice.Reset();
        m_keyboards.Reset();

        if (m_manager.Get() && m_initialized)
            m_manager->Shutdown();

        m_manager.Reset();
        m_initialized = false;
        m_focused = false;
        m_keys.Clear();
        m_previousKeys.Clear();
    }
};
