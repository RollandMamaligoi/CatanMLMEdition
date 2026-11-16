#include "app/UiTheme.h"

#include <SDL3/SDL_stdinc.h>

#include <filesystem>
#include <string>
#include <vector>

namespace catan::ui
{

namespace
{

struct FontFiles
{
    std::string regular;
    std::string bold;
};

std::string GetWindowsDirectory()
{
    for (const char* variable : {"SystemRoot", "windir", "WINDIR"})
    {
        if (const char* value = SDL_getenv(variable))
        {
            return value;
        }
    }
    return "C:/Windows";
}

std::vector<FontFiles> GetCandidateFontFiles()
{
    std::vector<FontFiles> candidates;
    const std::string windowsFonts = GetWindowsDirectory() + "/Fonts/";
    candidates.push_back({windowsFonts + "segoeui.ttf", windowsFonts + "segoeuib.ttf"});
    candidates.push_back({"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                          "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"});
    candidates.push_back({"/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
                          "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans-Bold.ttf"});
    candidates.push_back({"/usr/share/fonts/TTF/DejaVuSans.ttf", "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf"});
    candidates.push_back({"/System/Library/Fonts/Supplemental/Arial.ttf",
                          "/System/Library/Fonts/Supplemental/Arial Bold.ttf"});
    return candidates;
}

bool FileExists(const std::string& path)
{
    std::error_code error;
    return std::filesystem::exists(path, error);
}

} // namespace

void ApplyUiTheme(ImGuiStyle& style)
{
    ImGui::StyleColorsDark(&style);
    style.WindowRounding = 10.0f;
    style.ChildRounding = 8.0f;
    style.FrameRounding = 6.0f;
    style.PopupRounding = 8.0f;
    style.GrabRounding = 6.0f;
    style.WindowPadding = ImVec2(12.0f, 10.0f);
    style.FramePadding = ImVec2(10.0f, 6.0f);
    style.ItemSpacing = ImVec2(8.0f, 7.0f);
    style.WindowBorderSize = 0.0f;
    style.FontSizeBase = kBaseFontSize;

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(0.11f, 0.14f, 0.20f, 0.97f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.14f, 0.17f, 0.24f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.12f, 0.15f, 0.21f, 0.99f);
    colors[ImGuiCol_Button] = ImVec4(0.22f, 0.36f, 0.58f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.28f, 0.45f, 0.70f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.18f, 0.30f, 0.50f, 1.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.18f, 0.22f, 0.30f, 1.00f);
    colors[ImGuiCol_Separator] = ImVec4(0.30f, 0.35f, 0.45f, 1.00f);
    colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.02f, 0.03f, 0.05f, 0.70f);
}

UiFonts LoadUiFonts(ImFontAtlas& atlas)
{
    for (const FontFiles& files : GetCandidateFontFiles())
    {
        if (!FileExists(files.regular))
        {
            continue;
        }
        UiFonts fonts;
        fonts.regular = atlas.AddFontFromFileTTF(files.regular.c_str(), kBaseFontSize);
        fonts.bold = FileExists(files.bold) ? atlas.AddFontFromFileTTF(files.bold.c_str(), kBaseFontSize)
                                            : fonts.regular;
        return fonts;
    }
    ImFont* fallback = atlas.AddFontDefault();
    return {fallback, fallback};
}

} // namespace catan::ui
