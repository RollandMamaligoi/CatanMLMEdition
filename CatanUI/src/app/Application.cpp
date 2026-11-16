#include "app/Application.h"

#include "app/UiTheme.h"
#include "game/OfflineGameConnection.h"
#include "ui/ImGuiHelpers.h"
#include "ui/Palette.h"
#include "ui/ScreenLayout.h"

#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <algorithm>
#include <cmath>

namespace catan::ui
{

namespace
{

constexpr const char* kWindowTitle = "Catan - MLM Edition";

constexpr float kReferenceWidth = 1440.0f;
constexpr float kReferenceHeight = 900.0f;
constexpr float kMinUiScaleFactor = 0.8f;
constexpr float kMaxUiScaleFactor = 1.6f;
constexpr int kMinWindowWidth = 1100;
constexpr int kMinWindowHeight = 700;
constexpr float kMaxScreenFraction = 0.92f;

} // namespace

Application::~Application()
{
    Shutdown();
}

int Application::Run()
{
    if (!Initialize())
    {
        Shutdown();
        return 1;
    }
    m_isRunning = true;
    while (m_isRunning)
    {
        ProcessEvents();
        if ((SDL_GetWindowFlags(m_window) & SDL_WINDOW_MINIMIZED) != 0)
        {
            SDL_Delay(10);
            continue;
        }
        RenderFrame();
    }
    Shutdown();
    return 0;
}

bool Application::Initialize()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return false;
    }
    m_isSdlReady = true;

    const float displayScale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    const float scale = displayScale > 0.0f ? displayScale : 1.0f;
    SDL_Rect usableBounds{0, 0, kMinWindowWidth, kMinWindowHeight};
    SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &usableBounds);
    const int width = static_cast<int>(std::min(kReferenceWidth * scale, usableBounds.w * kMaxScreenFraction));
    const int height = static_cast<int>(std::min(kReferenceHeight * scale, usableBounds.h * kMaxScreenFraction));

    constexpr SDL_WindowFlags kWindowFlags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    m_window = SDL_CreateWindow(kWindowTitle, width, height, kWindowFlags);
    if (m_window == nullptr)
    {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        return false;
    }
    m_renderer = SDL_CreateRenderer(m_window, nullptr);
    if (m_renderer == nullptr)
    {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        return false;
    }
    SDL_SetRenderVSync(m_renderer, 1);
    SDL_SetWindowMinimumSize(m_window, kMinWindowWidth, kMinWindowHeight);
    SDL_SetWindowPosition(m_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    SDL_ShowWindow(m_window);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ApplyUiTheme(ImGui::GetStyle());
    m_unscaledStyle = ImGui::GetStyle();
    const UiFonts fonts = LoadUiFonts(*io.Fonts);

    ImGui_ImplSDL3_InitForSDLRenderer(m_window, m_renderer);
    ImGui_ImplSDLRenderer3_Init(m_renderer);
    m_isImGuiReady = true;

    m_gameScreen = std::make_unique<GameScreen>(std::make_unique<OfflineGameConnection>(), fonts);
    return true;
}

void Application::Shutdown()
{
    m_gameScreen.reset();
    if (m_isImGuiReady)
    {
        ImGui_ImplSDLRenderer3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        m_isImGuiReady = false;
    }
    if (m_renderer != nullptr)
    {
        SDL_DestroyRenderer(m_renderer);
        m_renderer = nullptr;
    }
    if (m_window != nullptr)
    {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
    if (m_isSdlReady)
    {
        SDL_Quit();
        m_isSdlReady = false;
    }
}

void Application::ProcessEvents()
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        ImGui_ImplSDL3_ProcessEvent(&event);
        const bool isMainWindowClosed =
            event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(m_window);
        if (event.type == SDL_EVENT_QUIT || isMainWindowClosed)
        {
            m_isRunning = false;
        }
    }
}

void Application::RenderFrame()
{
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ApplyUiScale(ComputeUiScale());
    ImGui::NewFrame();

    const ImGuiIO& io = ImGui::GetIO();
    const ScreenLayout layout = ComputeScreenLayout(ToVec2(io.DisplaySize), m_appliedUiScale);
    m_gameScreen->BuildFrame(layout, m_boardPainter);
    ImGui::Render();

    SDL_SetRenderScale(m_renderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
    const Color background = palette::kWindowBackground;
    SDL_SetRenderDrawColor(m_renderer, background.r, background.g, background.b, background.a);
    SDL_RenderClear(m_renderer);
    m_boardPainter.Flush(m_renderer);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), m_renderer);
    SDL_RenderPresent(m_renderer);
}

float Application::GetDisplayScale() const
{
    const float scale = SDL_GetDisplayContentScale(SDL_GetDisplayForWindow(m_window));
    return scale > 0.0f ? scale : 1.0f;
}

float Application::ComputeUiScale() const
{
    int width = 0;
    int height = 0;
    SDL_GetWindowSize(m_window, &width, &height);
    const float displayScale = GetDisplayScale();
    const float sizeFactor = std::min(static_cast<float>(width) / (kReferenceWidth * displayScale),
                                      static_cast<float>(height) / (kReferenceHeight * displayScale));
    return displayScale * std::clamp(sizeFactor, kMinUiScaleFactor, kMaxUiScaleFactor);
}

void Application::ApplyUiScale(float uiScale)
{
    constexpr float kMinScaleChange = 0.01f;
    if (std::abs(uiScale - m_appliedUiScale) < kMinScaleChange)
    {
        return;
    }
    ImGuiStyle& style = ImGui::GetStyle();
    style = m_unscaledStyle;
    style.ScaleAllSizes(uiScale);
    style.FontScaleDpi = uiScale;
    m_appliedUiScale = uiScale;
}

} // namespace catan::ui
