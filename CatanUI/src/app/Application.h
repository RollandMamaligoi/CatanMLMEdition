#pragma once

#include "render/SdlPainter.h"
#include "ui/GameScreen.h"

#include <SDL3/SDL.h>
#include <imgui.h>

#include <memory>

namespace catan::ui
{

class Application
{
  public:
    Application() = default;
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    int Run();

  private:
    bool Initialize();
    void Shutdown();
    void ProcessEvents();
    void RenderFrame();

    float GetDisplayScale() const;
    float ComputeUiScale() const;
    void ApplyUiScale(float uiScale);

    SDL_Window* m_window = nullptr;
    SDL_Renderer* m_renderer = nullptr;
    bool m_isSdlReady = false;
    bool m_isImGuiReady = false;
    bool m_isRunning = false;

    ImGuiStyle m_unscaledStyle;
    float m_appliedUiScale = 0.0f;

    SdlPainter m_boardPainter;
    std::unique_ptr<GameScreen> m_gameScreen;
};

} // namespace catan::ui
