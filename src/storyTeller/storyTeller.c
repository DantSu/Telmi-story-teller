#include <poll.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "system/system.h"
#include "system/keymap_hw.h"
#include "system/settings.h"
#include "system/settings_sync.h"
#include "system/display.h"
#include "system/device_model.h"

#include "./logs_helper.h"
#include "./time_helper.h"
#include "./app_lock.h"
#include "./app_brightness.h"
#include "./app_volume.h"
#include "./app_autosleep.h"
#include "./sdl_helper.h"
#include "./app_selector.h"
#include "./app_parameters.h"
#include "./headphone.h"

// for ev.value
#define RELEASED 0
#define PRESSED 1
#define REPEAT 2

// Global Variables
static int input_fd;
static struct input_event ev;
static struct pollfd fds[1];

bool keyinput_isValid(void) {
    read(input_fd, &ev, sizeof(ev));

    if (ev.type != EV_KEY || ev.value > REPEAT) {
        return false;
    }

    return true;
}

int main(int argc, char *argv[]) {
    srand(time(NULL));
    display_init();
    video_audio_init();
    settings_init();
    getDeviceModel();
    {
        char msg[64];
        snprintf(msg, sizeof(msg), "DEVICE_ID=%d", DEVICE_ID);
        writeLog("storyTeller", msg);
    }
    parameters_init();
    headphone_init();
    settings_setVolume(parameters_getAudioVolumeStartup(), true);
    settings_setBrightness(parameters_getScreenBrightnessStartup(), true, false);

    autosleep_init(parameters_getScreenOnInactivityTime(), parameters_getScreenOffInactivityTime());
    app_init();

    input_fd = open("/dev/input/event0", O_RDONLY);
    memset(&fds, 0, sizeof(fds));
    fds[0].fd = input_fd;
    fds[0].events = POLLIN;

    bool isMenuPressed = false;
    bool menuPreventDefault = false;
    bool startPowerPressed = false;
    long startPowerPressedTime = 0;
    bool startHoldPressed = false;
    bool startHoldTriggered = false;
    long startHoldPressedTime = 0;

    while (1) {
        if (autosleep_isSleepingTime() || (startPowerPressed && (get_time() - startPowerPressedTime) > 1)) {
            goto exit_loop;
        }

        if (startHoldPressed && !startHoldTriggered && (get_time() - startHoldPressedTime) >= 1) {
            startHoldTriggered = true;
            app_clearCurrentSave();
        }

        bool forceRefreshScreen = applock_checkLock();
        forceRefreshScreen = app_volume_checkDisplay() || forceRefreshScreen;
        forceRefreshScreen = app_brightness_checkDisplay() || forceRefreshScreen;
        app_update();
        headphone_check();

        if (poll(fds, 1, 0) > 0) {
            if (!keyinput_isValid()) {
                continue;
            }
            switch (ev.value) {
                case PRESSED:
                    switch (ev.code) {
                        case HW_BTN_MENU:
                            isMenuPressed = true;
                            forceRefreshScreen = applock_startTimer() || forceRefreshScreen;
                            if (applock_isLocked()) {
                                menuPreventDefault = true;
                            }
                            break;
                        case HW_BTN_POWER:
                            if (!applock_isLocked()) {
                                startPowerPressedTime = get_time();
                                startPowerPressed = true;
                            }
                            break;
                        case HW_BTN_START:
                        case HW_BTN_SELECT:
                            if (!applock_isLocked() && app_canClearCurrentSave()) {
                                startHoldPressedTime = get_time();
                                startHoldPressed = true;
                                startHoldTriggered = false;
                            }
                            break;
                    }
                    break;

                case RELEASED:
                    if (applock_isLocked()) {
                        if (ev.code == HW_BTN_MENU) {
                            forceRefreshScreen = applock_stopTimer() || forceRefreshScreen;
                        }
                        break;
                    }
                    autosleep_keepAwake();
                    switch (ev.code) {
                        case HW_BTN_POWER:
                            startPowerPressed = false;
                            break;
                        case HW_BTN_MENU:
                            if (!menuPreventDefault) {
                                app_menu();
                            }
                            isMenuPressed = false;
                            menuPreventDefault = false;
                            forceRefreshScreen = applock_stopTimer() || forceRefreshScreen;
                            break;
                        case HW_BTN_LEFT:
                            if (time_wait()) {
                                app_previous();
                            }
                            break;
                        case HW_BTN_RIGHT:
                            if (time_wait()) {
                                app_next();
                            }
                            break;
                        case HW_BTN_UP:
                            if (time_wait()) {
                                app_up();
                            }
                            break;
                        case HW_BTN_DOWN:
                            if (time_wait()) {
                                app_down();
                            }
                            break;
                        case HW_BTN_START:
                        case HW_BTN_SELECT: {
                            bool wasTriggered = startHoldTriggered;
                            startHoldPressed = false;
                            startHoldTriggered = false;
                            if (!wasTriggered && time_wait()) {
                                app_pause();
                            }
                            break;
                        }
                        case HW_BTN_A:
                        case HW_BTN_B:
                            if (time_wait()) {
                                app_ok();
                            }
                            break;
                        case HW_BTN_Y:
                        case HW_BTN_X:
                            if (time_wait()) {
                                app_home();
                            }
                            break;
                    }

                    if (isMenuPressed) {
                        switch (ev.code) {
                            case HW_BTN_L2:
                            case HW_BTN_VOLUME_DOWN:
                                forceRefreshScreen = app_brightness_down();
                                applock_stopTimer();
                                menuPreventDefault = true;
                                break;
                            case HW_BTN_R2:
                            case HW_BTN_VOLUME_UP:
                                forceRefreshScreen = app_brightness_up();
                                applock_stopTimer();
                                menuPreventDefault = true;
                                break;
                            default:
                                break;
                        }
                    } else {
                        switch (ev.code) {
                            case HW_BTN_VOLUME_DOWN:
                                forceRefreshScreen = app_volume_down();
                                break;
                            case HW_BTN_VOLUME_UP:
                                forceRefreshScreen = app_volume_up();
                                break;
                            default:
                                break;
                        }
                    }
                    break;

                default:
                    break;
            }
        }

        if (forceRefreshScreen) {
            app_forceRefreshScreen();
        }
    }

exit_loop:
    app_save();
    display_setScreen(true);
    video_audio_quit();
    system_shutdown();
    return EXIT_SUCCESS;
}
