/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  SubRip (SRT) subtitle parser.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "subtitleparser.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdio>


namespace
{
    /**
     *  Converts Windows-1252 text to UTF-8.
     */
    std::string Windows1252_To_UTF8(const std::string &text)
    {
        const int wide_length = MultiByteToWideChar(1252, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
        std::wstring wide(wide_length, L'\0');
        MultiByteToWideChar(1252, 0, text.data(), static_cast<int>(text.size()), &wide[0], wide_length);

        const int length = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wide_length, nullptr, 0, nullptr, nullptr);
        std::string result(length, '\0');
        WideCharToMultiByte(CP_UTF8, 0, wide.data(), wide_length, &result[0], length, nullptr, nullptr);
        return result;
    }


    bool Is_Valid_UTF8(const std::string &text)
    {
        return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0) > 0;
    }


    std::string Trim(const std::string &text)
    {
        const std::size_t first = text.find_first_not_of(" \t");
        if (first == std::string::npos) {
            return {};
        }
        return text.substr(first, text.find_last_not_of(" \t") - first + 1);
    }


    /**
     *  Splits the text into trimmed lines, accepting any line ending style.
     */
    std::vector<std::string> Split_Lines(const std::string &data)
    {
        std::vector<std::string> lines;
        std::string line;

        for (std::size_t i = 0; i < data.size(); ++i) {
            if (data[i] == '\r' || data[i] == '\n') {
                if (data[i] == '\r' && i + 1 < data.size() && data[i + 1] == '\n') {
                    ++i;
                }
                lines.push_back(Trim(line));
                line.clear();
            } else {
                line += data[i];
            }
        }

        lines.push_back(Trim(line));
        return lines;
    }


    /**
     *  Parses "HH:MM:SS,mmm". A dot is accepted as the decimal separator.
     */
    bool Parse_Time(const char *text, std::int64_t &time_ms)
    {
        unsigned int hours, minutes, seconds, milliseconds;
        char separator;

        if (std::sscanf(text, "%3u:%2u:%2u%c%3u", &hours, &minutes, &seconds, &separator, &milliseconds) != 5) {
            return false;
        }

        if ((separator != ',' && separator != '.') || minutes > 59 || seconds > 59) {
            return false;
        }

        time_ms = ((hours * 60ll + minutes) * 60ll + seconds) * 1000ll + milliseconds;
        return true;
    }


    bool Parse_Timing_Line(const std::string &line, SubtitleCue &cue)
    {
        const std::size_t arrow = line.find("-->");
        return arrow != std::string::npos
            && Parse_Time(line.c_str(), cue.StartMs)
            && Parse_Time(line.c_str() + arrow + 3, cue.EndMs);
    }


    bool Is_Number(const std::string &line)
    {
        return !line.empty() && std::all_of(line.begin(), line.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
    }


    /**
     *  Removes the formatting tags commonly found in SRT files (<i>, <b>, <u>,
     *  <font ...> and {\...}), which are not supported. Any other use of these
     *  brackets is kept.
     */
    std::string Strip_Tags(const std::string &text)
    {
        std::string result;

        for (std::size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '{' && i + 1 < text.size() && text[i + 1] == '\\') {
                const std::size_t end = text.find('}', i);
                if (end != std::string::npos) {
                    i = end;
                    continue;
                }
            }

            if (text[i] == '<') {
                const std::size_t end = text.find('>', i);
                if (end != std::string::npos) {
                    std::size_t pos = i + 1;
                    if (text[pos] == '/') {
                        ++pos;
                    }

                    std::string name;
                    while (pos < end && std::isalpha(static_cast<unsigned char>(text[pos]))) {
                        name += static_cast<char>(std::tolower(static_cast<unsigned char>(text[pos++])));
                    }

                    if ((pos == end || text[pos] == ' ') && (name == "i" || name == "b" || name == "u" || name == "font")) {
                        i = end;
                        continue;
                    }
                }
            }

            result += text[i];
        }

        return result;
    }
}


std::vector<SubtitleCue> Parse_SRT(std::string data)
{
    if (data.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        data.erase(0, 3);
    }

    if (data.empty()) {
        return {};
    }

    if (!Is_Valid_UTF8(data)) {
        data = Windows1252_To_UTF8(data);
    }

    const std::vector<std::string> lines = Split_Lines(data);
    std::vector<SubtitleCue> cues;

    std::size_t i = 0;
    while (i < lines.size()) {
        SubtitleCue cue;
        if (!Parse_Timing_Line(lines[i++], cue)) {
            continue;
        }

        for (; i < lines.size() && !lines[i].empty(); ++i) {
            /**
             *  Tolerate a missing blank line between two entries.
             */
            SubtitleCue next;
            if (Parse_Timing_Line(lines[i], next)
                || (Is_Number(lines[i]) && i + 1 < lines.size() && Parse_Timing_Line(lines[i + 1], next))) {
                break;
            }

            const std::string text = Trim(Strip_Tags(lines[i]));
            if (!text.empty()) {
                if (!cue.Text.empty()) {
                    cue.Text += '\n';
                }
                cue.Text += text;
            }
        }

        if (!cue.Text.empty() && cue.EndMs > cue.StartMs) {
            cues.push_back(std::move(cue));
        }
    }

    std::stable_sort(cues.begin(), cues.end(), [](const SubtitleCue &a, const SubtitleCue &b) {
        return a.StartMs < b.StartMs;
    });

    return cues;
}


std::string Subtitle_Text_At(const std::vector<SubtitleCue> &cues, std::int64_t time_ms)
{
    std::string text;

    for (const SubtitleCue &cue : cues) {
        if (cue.StartMs > time_ms) {
            break;
        }

        if (time_ms < cue.EndMs) {
            if (!text.empty()) {
                text += '\n';
            }
            text += cue.Text;
        }
    }

    return text;
}
