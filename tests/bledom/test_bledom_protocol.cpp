/*---------------------------------------------------------*\
| test_bledom_protocol.cpp                                  |
|                                                           |
|   Unit tests for the ELK-BLEDOM protocol helpers. The     |
|   expected frames come from the protocol table in         |
|   BLEDOMProtocol.h, which was captured from a real strip. |
|                                                           |
|   Build and run (any C++17 compiler, no OpenRGB/Qt):      |
|     g++ -std=c++17 -Wall -Wextra -I Controllers/BLEDOMController tests/bledom/test_bledom_protocol.cpp -o test_bledom && ./test_bledom
|     cl /std:c++17 /EHsc /W4 /I Controllers\BLEDOMController tests\bledom\test_bledom_protocol.cpp
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <cstdio>
#include <cstring>
#include <string>

#include "BLEDOMProtocol.h"

static int checks   = 0;
static int failures = 0;

#define CHECK(condition)                                                            \
    do                                                                              \
    {                                                                               \
        checks++;                                                                   \
        if(!(condition))                                                            \
        {                                                                           \
            failures++;                                                             \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);             \
        }                                                                           \
    } while(0)

static bool FrameEquals(const unsigned char* frame, const unsigned char (&expected)[BLEDOM_FRAME_SIZE])
{
    return(memcmp(frame, expected, BLEDOM_FRAME_SIZE) == 0);
}

static void TestFrames()
{
    unsigned char frame[BLEDOM_FRAME_SIZE];

    const unsigned char color[3] = { 0x12, 0x34, 0x56 };
    BLEDOMBuildColorFrame(frame, color);
    CHECK(FrameEquals(frame, { 0x7E, 0x07, 0x05, 0x03, 0x12, 0x34, 0x56, 0x10, 0xEF }));

    BLEDOMBuildPowerFrame(frame, true);
    CHECK(FrameEquals(frame, { 0x7E, 0x04, 0x04, 0xF0, 0x00, 0x01, 0xFF, 0x00, 0xEF }));

    BLEDOMBuildPowerFrame(frame, false);
    CHECK(FrameEquals(frame, { 0x7E, 0x04, 0x04, 0x00, 0x00, 0x00, 0xFF, 0x00, 0xEF }));

    BLEDOMBuildBrightnessFrame(frame, BLEDOM_BRIGHTNESS_MAX);
    CHECK(FrameEquals(frame, { 0x7E, 0x04, 0x01, 0x64, 0xFF, 0xFF, 0xFF, 0x00, 0xEF }));

    BLEDOMBuildSpeedFrame(frame, 50);
    CHECK(FrameEquals(frame, { 0x7E, 0x04, 0x02, 0x32, 0xFF, 0xFF, 0xFF, 0x00, 0xEF }));

    BLEDOMBuildEffectFrame(frame, BLEDOM_EFFECT_JUMP_7);
    CHECK(FrameEquals(frame, { 0x7E, 0x05, 0x03, 0x88, 0x03, 0xFF, 0xFF, 0x00, 0xEF }));
}

static void TestParseMAC()
{
    unsigned long long address = 0;

    CHECK(BLEDOMParseMAC("FF:FF:10:E0:4D:84", &address));
    CHECK(address == 0xFFFF10E04D84ULL);

    CHECK(BLEDOMParseMAC("be:ef:00:11:22:33", &address));
    CHECK(address == 0xBEEF00112233ULL);

    CHECK(!BLEDOMParseMAC("", &address));
    CHECK(!BLEDOMParseMAC("FF:FF:10:E0:4D", &address));
    CHECK(!BLEDOMParseMAC("FF-FF-10-E0-4D-84", &address));
    CHECK(!BLEDOMParseMAC("FF:FF:10:E0:4D:84:00", &address));
    CHECK(!BLEDOMParseMAC("FF:FF:10:E0:4D:84 ", &address));
    CHECK(!BLEDOMParseMAC("GG:FF:10:E0:4D:84", &address));
}

static void TestNearestPreset()
{
    /*-----------------------------------------------------*\
    | Exact presets map to themselves                       |
    \*-----------------------------------------------------*/
    for(unsigned char preset_idx = 0; preset_idx < BLEDOM_PRESET_COUNT; preset_idx++)
    {
        CHECK(BLEDOMNearestPreset(bledom_preset_rgb[preset_idx][0], bledom_preset_rgb[preset_idx][1], bledom_preset_rgb[preset_idx][2]) == preset_idx);
    }

    CHECK(BLEDOMNearestPreset(0x40, 0x00, 0x00) == 0);     /* dark red stays red, not white */
    CHECK(BLEDOMNearestPreset(0xFF, 0x60, 0x00) == 0);     /* red-orange stays red           */
    CHECK(BLEDOMNearestPreset(0xFF, 0x80, 0x00) == 3);     /* orange is closer to yellow     */
    CHECK(BLEDOMNearestPreset(0xFF, 0xE0, 0x00) == 3);     /* gold snaps to yellow           */
    CHECK(BLEDOMNearestPreset(0x80, 0x00, 0x80) == 5);     /* dark purple                    */
    CHECK(BLEDOMNearestPreset(0x00, 0x00, 0x00) == 6);     /* black has no hue: white        */
    CHECK(BLEDOMNearestPreset(0x20, 0x20, 0x20) == 6);     /* gray is white                  */

    /*-----------------------------------------------------*\
    | The result is always a valid offset for the effect    |
    | codes (BREATHING + idx stays below CROSS_FADE_RG)     |
    \*-----------------------------------------------------*/
    for(int red = 0; red < 256; red += 51)
    {
        for(int grn = 0; grn < 256; grn += 51)
        {
            for(int blu = 0; blu < 256; blu += 51)
            {
                CHECK(BLEDOMNearestPreset(red, grn, blu) < BLEDOM_PRESET_COUNT);
            }
        }
    }
    CHECK(BLEDOM_EFFECT_BREATHING + BLEDOM_PRESET_COUNT - 1 < BLEDOM_EFFECT_CROSS_FADE_RG);
}

static void TestCrossFade()
{
    CHECK(BLEDOMNearestPrimary(0xFF, 0x00, 0x00) == 0);
    CHECK(BLEDOMNearestPrimary(0x10, 0xC0, 0x80) == 1);
    CHECK(BLEDOMNearestPrimary(0x00, 0x40, 0x41) == 2);
    CHECK(BLEDOMNearestPrimary(0xFF, 0xFF, 0x00) == 0);    /* ties go to red, then green     */

    CHECK(BLEDOMCrossFadeEffect(0, 1) == BLEDOM_EFFECT_CROSS_FADE_RG);
    CHECK(BLEDOMCrossFadeEffect(1, 0) == BLEDOM_EFFECT_CROSS_FADE_RG);
    CHECK(BLEDOMCrossFadeEffect(0, 2) == BLEDOM_EFFECT_CROSS_FADE_RB);
    CHECK(BLEDOMCrossFadeEffect(2, 0) == BLEDOM_EFFECT_CROSS_FADE_RB);
    CHECK(BLEDOMCrossFadeEffect(1, 2) == BLEDOM_EFFECT_CROSS_FADE_GB);
    CHECK(BLEDOMCrossFadeEffect(2, 1) == BLEDOM_EFFECT_CROSS_FADE_GB);

    /*-----------------------------------------------------*\
    | Same color twice fades to the next primary            |
    \*-----------------------------------------------------*/
    CHECK(BLEDOMCrossFadeEffect(0, 0) == BLEDOM_EFFECT_CROSS_FADE_RG);
    CHECK(BLEDOMCrossFadeEffect(1, 1) == BLEDOM_EFFECT_CROSS_FADE_GB);
    CHECK(BLEDOMCrossFadeEffect(2, 2) == BLEDOM_EFFECT_CROSS_FADE_RB);
}

int main()
{
    TestFrames();
    TestParseMAC();
    TestNearestPreset();
    TestCrossFade();

    printf("%d checks, %d failed\n", checks, failures);

    return(failures == 0 ? 0 : 1);
}
