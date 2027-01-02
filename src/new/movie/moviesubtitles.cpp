/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Subtitles for fullscreen modern movies.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "moviesubtitles.h"

#include "ccfile.h"
#include "debughandler.h"
#include "movieplayback.h"
#include "subtitleparser.h"
#include "uicontrol.h"
#include "vinifera_imgui.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <cstdint>
#include <list>
#include <string>
#include <vector>


bool MovieSubtitles::IsEnabled = true;


namespace
{
    /**
     *  The sizes in UI.INI refer to a screen of this height and are scaled up
     *  to the window, so subtitles take up the same space at any resolution.
     */
    constexpr float REFERENCE_HEIGHT = 480.0f;

    /**
     *  Sanity limit, real subtitle files are a few kilobytes in size.
     */
    constexpr int MAX_FILE_SIZE = 4 * 1024 * 1024;

    /**
     *  A system font made available to ImGui. ImGui reads glyphs from Data on
     *  demand, so it has to stay in place for as long as the font exists.
     */
    struct LoadedFont
    {
        std::string Name;
        int Weight = 0;
        std::vector<unsigned char> Data;
        ImFont *Font = nullptr;
    };

    std::list<LoadedFont> Fonts;

    std::vector<SubtitleCue> Cues;
    std::string CurrentText;
    UIControlsClass Style;
    ImFont *StyleFont = nullptr;


    std::uint32_t Read_Big_Endian(const unsigned char *data)
    {
        return (std::uint32_t(data[0]) << 24) | (std::uint32_t(data[1]) << 16) | (std::uint32_t(data[2]) << 8) | data[3];
    }


    /**
     *  Fetches the file data of an installed font from Windows. Font collections
     *  are returned as a whole, with face_index set to the requested font.
     */
    bool Get_System_Font_Data(const char *name, int weight, std::vector<unsigned char> &data, int &face_index)
    {
        constexpr DWORD TTC_TABLE = 0x66637474; // 'ttcf'

        HDC hdc = CreateCompatibleDC(nullptr);
        if (hdc == nullptr) {
            return false;
        }

        HFONT font = CreateFontA(32, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS,
            CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FF_SWISS | DEFAULT_PITCH, name);
        if (font == nullptr) {
            DeleteDC(hdc);
            return false;
        }

        HGDIOBJ old_font = SelectObject(hdc, font);

        face_index = 0;
        bool ok = false;

        const DWORD font_size = GetFontData(hdc, 0, 0, nullptr, 0);
        const DWORD collection_size = GetFontData(hdc, TTC_TABLE, 0, nullptr, 0);

        if (collection_size != GDI_ERROR && collection_size >= 12) {
            data.resize(collection_size);
            ok = GetFontData(hdc, TTC_TABLE, 0, data.data(), collection_size) == collection_size;

            /**
             *  Without a table, the data starts at the selected font and runs to
             *  the end of the file, which reveals its offset in the collection.
             */
            if (ok && font_size != GDI_ERROR && font_size <= collection_size) {
                const std::uint32_t offset = collection_size - font_size;
                const std::uint32_t count = std::min<std::uint32_t>(Read_Big_Endian(&data[8]), (collection_size - 12) / 4);
                for (std::uint32_t i = 0; i < count; ++i) {
                    if (Read_Big_Endian(&data[12 + i * 4]) == offset) {
                        face_index = static_cast<int>(i);
                        break;
                    }
                }
            }
        } else if (font_size != GDI_ERROR && font_size > 0) {
            data.resize(font_size);
            ok = GetFontData(hdc, 0, 0, data.data(), font_size) == font_size;
        }

        SelectObject(hdc, old_font);
        DeleteObject(font);
        DeleteDC(hdc);
        return ok;
    }


    /**
     *  Returns the ImGui font for a system font, loading it on first use.
     *  Returns null if that fails, in which case ImGui's own font is used.
     */
    ImFont *Get_Font(const std::string &name, int weight)
    {
        for (const LoadedFont &entry : Fonts) {
            if (entry.Name == name && entry.Weight == weight) {
                return entry.Font;
            }
        }

        LoadedFont &entry = Fonts.emplace_back();
        entry.Name = name;
        entry.Weight = weight;

        int face_index = 0;
        if (Get_System_Font_Data(name.c_str(), weight, entry.Data, face_index)) {
            ImFontAtlas *atlas = ImGui::GetIO().Fonts;

            /**
             *  The first font in the atlas is the default one. ImGui only adds its
             *  own on the first frame, so make sure we do not take its place.
             */
            if (atlas->Fonts.empty()) {
                atlas->AddFontDefault();
            }

            ImFontConfig config;
            config.FontDataOwnedByAtlas = false;
            config.FontNo = face_index;
            config.Flags |= ImFontFlags_NoLoadError;
            entry.Font = atlas->AddFontFromMemoryTTF(entry.Data.data(), static_cast<int>(entry.Data.size()), 0.0f, &config);
        }

        if (entry.Font == nullptr) {
            DEBUG_WARNING("Movie subtitles: failed to load font \"{}\", using the built-in one.\n", name);
        }

        return entry.Font;
    }
}


void MovieSubtitles::Begin(const char *movie_name)
{
    End();

    if (!IsEnabled || !ViniferaImGui::Is_Initialized()) {
        return;
    }

    const std::string filename = Normalize_Movie_Basename(movie_name) + ".SRT";

    CCFileClass file(filename.c_str());
    if (!file.Is_Available()) {
        return;
    }

    const int size = static_cast<int>(file.Size());
    if (size <= 0 || size > MAX_FILE_SIZE || !file.Open(FILE_ACCESS_READ)) {
        DEBUG_WARNING("Movie subtitles: failed to open \"{}\".\n", filename);
        return;
    }

    std::string data(size, '\0');
    const long read = file.Read(&data[0], size);
    file.Close();

    if (read != size) {
        DEBUG_WARNING("Movie subtitles: failed to read \"{}\".\n", filename);
        return;
    }

    Cues = Parse_SRT(std::move(data));
    if (Cues.empty()) {
        DEBUG_WARNING("Movie subtitles: \"{}\" contains no valid subtitles.\n", filename);
        return;
    }

    DEBUG_INFO("Movie subtitles: loaded {} entries from \"{}\".\n", Cues.size(), filename);

    /**
     *  The global UI controls are only read once a side has been chosen, which
     *  is too late for startup and campaign intro movies.
     */
    Style.Read_INI_File("UI.INI", true);
    Style.Read_INI_File("UIOVERRIDES.INI");

    StyleFont = Get_Font(Style.SubtitleFontName, Style.SubtitleFontWeight);
}


void MovieSubtitles::Set_Time(std::int64_t time_ms)
{
    if (!Cues.empty()) {
        CurrentText = Subtitle_Text_At(Cues, time_ms);
    }
}


void MovieSubtitles::End()
{
    Cues.clear();
    CurrentText.clear();
}


void MovieSubtitles::Draw_Overlay()
{
    if (CurrentText.empty()) {
        return;
    }

    const ImGuiViewport *viewport = ImGui::GetMainViewport();
    const float scale = viewport->Size.y / REFERENCE_HEIGHT;
    const float font_size = std::max(Style.SubtitleFontHeight * scale, 8.0f);
    const float wrap_width = viewport->Size.x - 2.0f * Style.SubtitleMarginX * scale;

    if (wrap_width <= font_size) {
        return;
    }

    ImFont *font = StyleFont != nullptr ? StyleFont : ImGui::GetFont();

    /**
     *  Break the text into lines ourselves, as ImGui can not center them.
     */
    struct Line
    {
        const char *Start;
        const char *End;
    };

    std::vector<Line> lines;
    const char *text = CurrentText.c_str();
    const char *const text_end = text + CurrentText.size();

    while (text < text_end) {
        const char *const paragraph_end = std::find(text, text_end, '\n');

        while (text < paragraph_end) {
            const char *line_end = font->CalcWordWrapPosition(font_size, text, paragraph_end, wrap_width);
            if (line_end <= text) {
                line_end = paragraph_end;
            }

            lines.push_back({ text, line_end });

            text = line_end;
            while (text < paragraph_end && *text == ' ') {
                ++text;
            }
        }

        text = paragraph_end + (paragraph_end < text_end ? 1 : 0);
    }

    const RGBStruct &text_rgb = Style.SubtitleTextColor;
    const RGBStruct &outline_rgb = Style.SubtitleOutlineColor;
    const ImU32 text_color = IM_COL32(text_rgb.R, text_rgb.G, text_rgb.B, 255);
    const ImU32 outline_color = IM_COL32(outline_rgb.R, outline_rgb.G, outline_rgb.B, 255);
    const float outline = Style.SubtitleOutlineWidth * scale;

    ImDrawList *draw_list = ImGui::GetForegroundDrawList();
    float y = viewport->Pos.y + viewport->Size.y - Style.SubtitleMarginBottom * scale - font_size * lines.size();

    for (const Line &line : lines) {
        const float width = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, line.Start, line.End).x;
        const float x = viewport->Pos.x + (viewport->Size.x - width) * 0.5f;

        if (outline > 0.0f) {
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx != 0 || dy != 0) {
                        /**
                         *  Shorten the diagonals to keep the outline evenly wide.
                         */
                        const float distance = dx != 0 && dy != 0 ? outline * 0.7071f : outline;
                        draw_list->AddText(font, font_size, ImVec2(x + dx * distance, y + dy * distance), outline_color, line.Start, line.End);
                    }
                }
            }
        }

        draw_list->AddText(font, font_size, ImVec2(x, y), text_color, line.Start, line.End);
        y += font_size;
    }
}


void MovieSubtitles::Release_Fonts()
{
    End();
    Fonts.clear();
    StyleFont = nullptr;
}
