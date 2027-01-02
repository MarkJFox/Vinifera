/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  SubRip (SRT) subtitle parser.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include <cstdint>
#include <string>
#include <vector>


/**
 *  A single subtitle with its display interval in milliseconds. The text is
 *  UTF-8 and may contain line breaks.
 */
struct SubtitleCue
{
    std::int64_t StartMs = 0;
    std::int64_t EndMs = 0;
    std::string Text;
};


/**
 *  Parses the contents of an SRT file. Files are expected to be UTF-8; anything
 *  that is not valid UTF-8 is treated as Windows-1252. Malformed entries are
 *  skipped. The result is sorted by start time.
 */
std::vector<SubtitleCue> Parse_SRT(std::string data);

/**
 *  Returns the text to show at the given time, or an empty string. Cues that
 *  overlap are stacked on separate lines.
 */
std::string Subtitle_Text_At(const std::vector<SubtitleCue> &cues, std::int64_t time_ms);
