#ifndef STORYTELLER_BATTERY__
#define STORYTELLER_BATTERY__

#include "system/battery.h"
#include "./time_helper.h"

static int app_battery_percentage = 0;
static long int app_battery_percentageTime = 0;
static long int app_battery_startTime = 0;
static long int app_battery_lastCriticalCheck = 0;
static int app_battery_lowCount = 0;

static int app_battery_getPercentage(void)
{
    long int time = get_time();
    if(app_battery_percentageTime < time) {
        app_battery_percentageTime = time + 10;
        app_battery_percentage = battery_getPercentage();
    }
    return app_battery_percentage;
}

static bool app_battery_isCritical(int threshold)
{
    if (threshold <= 0) {
        return false;
    }
    long int now = get_time();
    if (app_battery_startTime == 0) {
        app_battery_startTime = now;
        return false;
    }
    if (now - app_battery_startTime < 30) {
        return false;
    }
    if (now - app_battery_lastCriticalCheck < 10) {
        return false;
    }
    app_battery_lastCriticalCheck = now;

    if (!exists("/tmp/percBat")) {
        app_battery_lowCount = 0;
        return false;
    }
    int pct = app_battery_getPercentage();
    if (pct >= 500 || pct > threshold) {
        app_battery_lowCount = 0;
        return false;
    }
    app_battery_lowCount++;
    return app_battery_lowCount >= 3;
}

#endif // STORYTELLER_BATTERY__