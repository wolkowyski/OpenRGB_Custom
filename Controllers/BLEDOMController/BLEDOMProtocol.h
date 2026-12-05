/*---------------------------------------------------------*\
| BLEDOMProtocol.h                                          |
|                                                           |
|   ELK-BLEDOM Bluetooth LE LED strip protocol: frame       |
|   builders, MAC parsing and the mapping from OpenRGB      |
|   colors to the firmware's built-in effects. Pure         |
|   functions with no platform dependencies, so they are    |
|   unit tested on their own (tests/bledom).                |
|                                                           |
|   Braian Wolkowyski                           21 Nov 2026 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <cstdio>
#include <string>

/*---------------------------------------------------------*\
| ELK-BLEDOM protocol                                       |
|                                                           |
|   The strip exposes service FFF0. Commands are 9 byte     |
|   frames (7E .. .. .. .. .. .. .. EF) written without     |
|   response to characteristic FFF3 (FFE9 on some           |
|   variants).                                              |
|                                                           |
|   Color       7E 07 05 03 RR GG BB 10 EF                  |
|   Power on    7E 04 04 F0 00 01 FF 00 EF                  |
|   Power off   7E 04 04 00 00 00 FF 00 EF                  |
|   Brightness  7E 04 01 BB FF FF FF 00 EF  (BB 0-100)      |
|   Speed       7E 04 02 SS FF FF FF 00 EF  (SS 0-100)      |
|   Effect      7E 05 03 EE 03 FF FF 00 EF  (EE see below)  |
|                                                           |
|   A color frame does not wake the strip from power off,   |
|   the power on frame has to be sent first. The controller |
|   accepts a single BLE connection, so the phone app must  |
|   be disconnected while OpenRGB runs.                     |
|                                                           |
|   Some firmwares ignore the brightness frame while an     |
|   effect runs (the tested strip and its phone app both    |
|   behave that way). It is still sent for the ones that    |
|   support it.                                             |
\*---------------------------------------------------------*/
#define BLEDOM_FRAME_SIZE           9

#define BLEDOM_BRIGHTNESS_MAX       100

#define BLEDOM_SPEED_MAX            100

/*---------------------------------------------------------*\
| Built-in effects                                          |
|   The single color effects take an offset into the preset |
|   color list below (red, green, blue, yellow, cyan,       |
|   purple, white).                                         |
\*---------------------------------------------------------*/
#define BLEDOM_EFFECT_JUMP_3        0x87    /* jump between red, green and blue              */
#define BLEDOM_EFFECT_JUMP_7        0x88    /* jump between 7 colors                         */
#define BLEDOM_EFFECT_CROSS_FADE_3  0x89    /* cross fade between red, green and blue        */
#define BLEDOM_EFFECT_BREATHING_7   0x8A    /* fade in and out, cycling through 7 colors     */
#define BLEDOM_EFFECT_BREATHING     0x8B    /* + preset index, single color breathing        */
#define BLEDOM_EFFECT_CROSS_FADE_RG 0x92    /* cross fade between red and green              */
#define BLEDOM_EFFECT_CROSS_FADE_RB 0x93    /* cross fade between red and blue               */
#define BLEDOM_EFFECT_CROSS_FADE_GB 0x94    /* cross fade between green and blue             */
#define BLEDOM_EFFECT_STROBE_7      0x95    /* strobe cycling through 7 colors               */
#define BLEDOM_EFFECT_STROBE        0x96    /* + preset index, single color strobe           */
#define BLEDOM_PRESET_COUNT         7

/*---------------------------------------------------------*\
| Colors available to the firmware's single color effects,  |
| in the order of their effect codes                        |
\*---------------------------------------------------------*/
static const unsigned char bledom_preset_rgb[BLEDOM_PRESET_COUNT][3] =
{
    { 0xFF, 0x00, 0x00 },               /* Red              */
    { 0x00, 0xFF, 0x00 },               /* Green            */
    { 0x00, 0x00, 0xFF },               /* Blue             */
    { 0xFF, 0xFF, 0x00 },               /* Yellow           */
    { 0x00, 0xFF, 0xFF },               /* Cyan             */
    { 0xFF, 0x00, 0xFF },               /* Purple           */
    { 0xFF, 0xFF, 0xFF },               /* White            */
};

/*---------------------------------------------------------*\
| Frame builders                                            |
\*---------------------------------------------------------*/
inline void BLEDOMBuildFrame(unsigned char* frame, unsigned char b1, unsigned char b2, unsigned char b3, unsigned char b4, unsigned char b5, unsigned char b6, unsigned char b7)
{
    frame[0] = 0x7E;
    frame[1] = b1;
    frame[2] = b2;
    frame[3] = b3;
    frame[4] = b4;
    frame[5] = b5;
    frame[6] = b6;
    frame[7] = b7;
    frame[8] = 0xEF;
}

inline void BLEDOMBuildColorFrame(unsigned char* frame, const unsigned char* color)
{
    BLEDOMBuildFrame(frame, 0x07, 0x05, 0x03, color[0], color[1], color[2], 0x10);
}

inline void BLEDOMBuildPowerFrame(unsigned char* frame, bool on)
{
    if(on)
    {
        BLEDOMBuildFrame(frame, 0x04, 0x04, 0xF0, 0x00, 0x01, 0xFF, 0x00);
    }
    else
    {
        BLEDOMBuildFrame(frame, 0x04, 0x04, 0x00, 0x00, 0x00, 0xFF, 0x00);
    }
}

inline void BLEDOMBuildBrightnessFrame(unsigned char* frame, unsigned char brightness)
{
    BLEDOMBuildFrame(frame, 0x04, 0x01, brightness, 0xFF, 0xFF, 0xFF, 0x00);
}

inline void BLEDOMBuildSpeedFrame(unsigned char* frame, unsigned char speed)
{
    BLEDOMBuildFrame(frame, 0x04, 0x02, speed, 0xFF, 0xFF, 0xFF, 0x00);
}

inline void BLEDOMBuildEffectFrame(unsigned char* frame, unsigned char effect)
{
    BLEDOMBuildFrame(frame, 0x05, 0x03, effect, 0x03, 0xFF, 0xFF, 0x00);
}

/*---------------------------------------------------------*\
| Parse "AA:BB:CC:DD:EE:FF" into the 48-bit address WinRT   |
| expects. Anything after the last byte is rejected.        |
\*---------------------------------------------------------*/
inline bool BLEDOMParseMAC(const std::string& mac, unsigned long long* out_address)
{
    unsigned int    bytes[6];
    char            trailing;

    if(sscanf(mac.c_str(), "%2x:%2x:%2x:%2x:%2x:%2x%c",
              &bytes[0], &bytes[1], &bytes[2], &bytes[3], &bytes[4], &bytes[5], &trailing) != 6)
    {
        return(false);
    }

    *out_address = 0;

    for(int byte_idx = 0; byte_idx < 6; byte_idx++)
    {
        *out_address = (*out_address << 8) | (bytes[byte_idx] & 0xFF);
    }

    return(true);
}

/*---------------------------------------------------------*\
| Find the preset closest to a color. Colors are normalized |
| to their brightest channel first, so a dark red still     |
| maps to red instead of white. Black maps to white.        |
\*---------------------------------------------------------*/
inline unsigned char BLEDOMNearestPreset(int red, int grn, int blu)
{
    int max_channel = red;

    if(grn > max_channel)
    {
        max_channel = grn;
    }

    if(blu > max_channel)
    {
        max_channel = blu;
    }

    if(max_channel == 0)
    {
        return(BLEDOM_PRESET_COUNT - 1);
    }

    red = (red * 255) / max_channel;
    grn = (grn * 255) / max_channel;
    blu = (blu * 255) / max_channel;

    unsigned char   best_idx      = 0;
    int             best_distance = -1;

    for(unsigned char preset_idx = 0; preset_idx < BLEDOM_PRESET_COUNT; preset_idx++)
    {
        int diff_red = red - bledom_preset_rgb[preset_idx][0];
        int diff_grn = grn - bledom_preset_rgb[preset_idx][1];
        int diff_blu = blu - bledom_preset_rgb[preset_idx][2];
        int distance = (diff_red * diff_red) + (diff_grn * diff_grn) + (diff_blu * diff_blu);

        if(best_distance < 0 || distance < best_distance)
        {
            best_distance = distance;
            best_idx      = preset_idx;
        }
    }

    return(best_idx);
}

/*---------------------------------------------------------*\
| The two color cross fades only exist for pairs of red,    |
| green and blue. Each color snaps to its strongest channel |
| (0 = red, 1 = green, 2 = blue).                           |
\*---------------------------------------------------------*/
inline int BLEDOMNearestPrimary(int red, int grn, int blu)
{
    if(red >= grn && red >= blu)
    {
        return(0);
    }

    if(grn >= blu)
    {
        return(1);
    }

    return(2);
}

inline unsigned char BLEDOMCrossFadeEffect(int first, int second)
{
    /*-----------------------------------------------------*\
    | Both colors on the same primary: fade to the next one |
    \*-----------------------------------------------------*/
    if(first == second)
    {
        second = (first + 1) % 3;
    }

    if(first > second)
    {
        int temp = first;
        first    = second;
        second   = temp;
    }

    if(first == 0 && second == 1)
    {
        return(BLEDOM_EFFECT_CROSS_FADE_RG);
    }

    if(first == 0)
    {
        return(BLEDOM_EFFECT_CROSS_FADE_RB);
    }

    return(BLEDOM_EFFECT_CROSS_FADE_GB);
}
