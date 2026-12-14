#ifndef STORYTELLER_APP_PARAMETERS__
#define STORYTELLER_APP_PARAMETERS__

#include "utils/json.h"

static double app_parameters_audioVolumeStartup = 0.3;
static double app_parameters_audioVolumeMax = 0.6;
static double app_parameters_audioVolumeMaxNightMode = -1.0;
static bool app_parameters_nightModeActive = false;
static double app_parameters_systemAudioVolumeMax = 25.0;
static double app_parameters_screenBrightnessStartup = 0.3;
static double app_parameters_screenBrightnessMax = 0.6;
static double app_parameters_systemScreenBrightnessMax = 10.0;
static int app_parameters_screenOnInactivityTime = 120;
static int app_parameters_screenOffInactivityTime = 300;
static int app_parameters_musicInactivityTime = 3600;
static bool app_parameters_storyDisplayTiles = false;
static bool app_parameters_storyDisableNightMode = false;
static bool app_parameters_storyDisableTimeline = false;
static bool app_parameters_musicDisableRepeatModes = false;

#define APP_PARAMETERS_PATH "/mnt/SDCARD/Saves/.parameters"

void parameters_setNightModeActive(bool active) {
    app_parameters_nightModeActive = active;
}

bool parameters_isNightModeActive(void) {
    return app_parameters_nightModeActive;
}

int parameters_getAudioVolumeStartup() {
    return (int) (app_parameters_audioVolumeStartup * app_parameters_systemAudioVolumeMax + 0.5);
}

int parameters_getAudioVolumeMax() {
    double cap = app_parameters_audioVolumeMax;
    if (app_parameters_nightModeActive &&
        app_parameters_audioVolumeMaxNightMode >= 0.0 &&
        app_parameters_audioVolumeMaxNightMode < cap) {
        cap = app_parameters_audioVolumeMaxNightMode;
    }
    return (int) (cap * app_parameters_systemAudioVolumeMax + 0.5);
}

int parameters_getSystemAudioVolumeMax(void) {
    return app_parameters_systemAudioVolumeMax;
}

int parameters_getAudioVolumeValidation(int audioVolume) {
    return audioVolume > parameters_getAudioVolumeMax() ? parameters_getAudioVolumeMax() : audioVolume;
}

int parameters_getScreenBrightnessStartup() {
    return (int) (app_parameters_screenBrightnessStartup * app_parameters_systemScreenBrightnessMax + 0.5);
}

int parameters_getScreenBrightnessMax() {
    return (int) (app_parameters_screenBrightnessMax * app_parameters_systemScreenBrightnessMax + 0.5);
}

int parameters_getSystemScreenBrightnessMax(void) {
    return app_parameters_systemScreenBrightnessMax;
}

int parameters_getScreenBrightnessValidation(int brightness) {
    return brightness > parameters_getScreenBrightnessMax() ? parameters_getScreenBrightnessMax() : brightness;
}

int parameters_getScreenOnInactivityTime() {
    return app_parameters_screenOnInactivityTime;
}

int parameters_getScreenOffInactivityTime() {
    return app_parameters_screenOffInactivityTime;
}

int parameters_getMusicInactivityTime() {
    return app_parameters_musicInactivityTime;
}

bool parameters_getStoryDisplayNine() {
    return app_parameters_storyDisplayTiles;
}

bool parameters_getStoryDisableNightMode() {
    return app_parameters_storyDisableNightMode;
}

bool parameters_getStoryDisableTimeline() {
    return app_parameters_storyDisableTimeline;
}

bool parameters_getMusicDisableRepeatModes() {
    return app_parameters_musicDisableRepeatModes;
}

static void parameters_readBool(cJSON *parameters, const char *key, bool *dest) {
    cJSON *item = cJSON_GetObjectItem(parameters, key);
    if (item != NULL && !cJSON_IsNull(item)) {
        json_getBool(parameters, key, dest);
    }
}

void parameters_init(void) {
    cJSON *parameters = json_load(APP_PARAMETERS_PATH);
    if (parameters != NULL) {
        json_getDouble(parameters, "audioVolumeStartup", &app_parameters_audioVolumeStartup);
        json_getDouble(parameters, "audioVolumeMax", &app_parameters_audioVolumeMax);
        json_getDouble(parameters, "audioVolumeMaxNightMode", &app_parameters_audioVolumeMaxNightMode);
        json_getDouble(parameters, "screenBrightnessStartup", &app_parameters_screenBrightnessStartup);
        json_getDouble(parameters, "screenBrightnessMax", &app_parameters_screenBrightnessMax);
        json_getInt(parameters, "screenOnInactivityTime", &app_parameters_screenOnInactivityTime);
        json_getInt(parameters, "screenOffInactivityTime", &app_parameters_screenOffInactivityTime);
        json_getInt(parameters, "musicInactivityTime", &app_parameters_musicInactivityTime);
        parameters_readBool(parameters, "storyDisplayTiles", &app_parameters_storyDisplayTiles);
        parameters_readBool(parameters, "storyDisableNightMode", &app_parameters_storyDisableNightMode);
        parameters_readBool(parameters, "storyDisableTimeline", &app_parameters_storyDisableTimeline);
        parameters_readBool(parameters, "musicDisableRepeatModes", &app_parameters_musicDisableRepeatModes);
        cJSON_Delete(parameters);
    }
}

#endif // STORYTELLER_APP_PARAMETERS__