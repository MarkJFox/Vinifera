/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Subtitles for fullscreen modern movies.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include <cstdint>


namespace MovieSubtitles
{
    /**
     *  Choice of the player ("MovieSubtitles=" in SUN.INI).
     */
    extern bool IsEnabled;

    /**
     *  Loads the subtitles (<basename>.SRT) of a movie that is about to play.
     *  Does nothing if there are none or the player turned them off.
     */
    void Begin(const char *movie_name);

    /**
     *  Selects the subtitle that belongs to the given movie time.
     */
    void Set_Time(std::int64_t time_ms);

    /**
     *  Discards the subtitles of the current movie.
     */
    void End();

    /**
     *  Draws the current subtitle. Must be called within an ImGui frame.
     */
    void Draw_Overlay();

    /**
     *  Forgets the loaded fonts. Must be called when the ImGui context that
     *  owns them is destroyed.
     */
    void Release_Fonts();
}
