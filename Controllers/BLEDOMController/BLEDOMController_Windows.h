/*---------------------------------------------------------*\
| BLEDOMController_Windows.h                                |
|                                                           |
|   Driver for ELK-BLEDOM Bluetooth LE LED strips           |
|   (Windows, WinRT Bluetooth LE GATT API)                  |
|                                                           |
|   Braian Wolkowyski                           21 Nov 2026 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

#include "BLEDOMProtocol.h"

/*---------------------------------------------------------*\
| Timing (the frames themselves are in BLEDOMProtocol.h)    |
\*---------------------------------------------------------*/
#define BLEDOM_MIN_WRITE_INTERVAL   30      /* ms between writes, faster updates get dropped */
#define BLEDOM_COMMAND_SETTLE_TIME  250     /* ms after power/effect/speed/brightness frames */
#define BLEDOM_RECONNECT_INTERVAL   5000    /* ms between reconnection attempts              */
#define BLEDOM_SHUTDOWN_DRAIN_TIME  3000    /* ms to let queued writes go out before closing */
#define BLEDOM_MAX_FRAMES           5       /* power, effect, speed, brightness, color       */

enum
{
    BLEDOM_POWER_UNKNOWN            = 0,
    BLEDOM_POWER_OFF                = 1,
    BLEDOM_POWER_ON                 = 2,
};

struct BLEDOMWinRTState;

class BLEDOMController
{
public:
    BLEDOMController(std::string dev_name, std::string mac);
    ~BLEDOMController();

    std::string GetName();
    std::string GetMAC();
    std::string GetLocation();

    /*-----------------------------------------------------*\
    | All calls are non-blocking. The worker thread only    |
    | sends the most recent request, so fast effects never  |
    | build up a backlog of BLE writes.                     |
    \*-----------------------------------------------------*/
    void        SetColor(unsigned char red, unsigned char grn, unsigned char blu);
    void        SetEffect(unsigned char effect, unsigned char speed, unsigned char brightness);
    void        SetPower(bool on);

    static bool ParseMAC(std::string mac, unsigned long long* address);

private:
    std::string             name;
    std::string             mac_string;
    unsigned long long      address;

    BLEDOMWinRTState*       winrt_state;
    std::thread*            worker_thread;

    /*-----------------------------------------------------*\
    | Only accessed by the worker thread                    |
    \*-----------------------------------------------------*/
    bool                    connected;
    unsigned int            connect_failures;

    /*-----------------------------------------------------*\
    | Shared with the worker thread, protected by           |
    | pending_mutex. requested_* hold the state the strip   |
    | should be in, *_pending mark what still has to be     |
    | sent. -1 means unknown.                               |
    \*-----------------------------------------------------*/
    std::mutex              pending_mutex;
    std::condition_variable pending_cv;
    bool                    worker_running;

    bool                    power_pending;
    int                     requested_power;
    bool                    brightness_pending;
    int                     requested_brightness;
    bool                    speed_pending;
    int                     requested_speed;
    bool                    effect_pending;
    int                     requested_effect;
    bool                    color_pending;
    unsigned char           pending_color[3];

    void        WorkerThreadFunction();
    bool        AnyPending();
    void        RequestPowerOn();
    void        RequestBrightness(int brightness);
    bool        Connect();
    void        Disconnect();
    void        ReportConnectFailure(const char* reason);
    bool        WriteFrame(unsigned char* frame);
};
