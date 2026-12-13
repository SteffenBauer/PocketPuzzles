#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>

#include "inkview.h"
#include "frontend/main.h"

#ifdef PB_DEBUGLOG
#include <signal.h>
#include <unistd.h>
static FILE *dbg_fp;
static void dbg(const char *fmt, ...) {
    va_list ap;
    if (!dbg_fp) dbg_fp = fopen("/mnt/ext1/SGTPuzzles.log", "a");
    if (!dbg_fp) return;
    va_start(ap, fmt);
    vfprintf(dbg_fp, fmt, ap);
    va_end(ap);
    fputc('\n', dbg_fp);
    fflush(dbg_fp);
    fsync(fileno(dbg_fp));
}
static void dbg_signal(int sig) {
    dbg("FATAL: caught signal %d", sig);
    signal(sig, SIG_DFL);
    raise(sig);
}
#define DBG(...) dbg(__VA_ARGS__)
#else
#define DBG(...) ((void)0)
#endif

#define MIN_FW_MAJOR 5

#ifdef PB_NO_INVERSION
// SDK < 6.8 headers lack the screen inversion (dark mode) API.
#define APP_CAPABILITY_SUPPORT_SCREEN_INVERSION 0
#define EVT_SCREEN_INVERSION_MODE_CHANGED (-1)
#endif

void switchToParamScreen() {
    SCREEN.currentScreen = SCREEN_PARAMS;
    SCREEN.tap           = &paramTap;
    SCREEN.long_tap      = &paramLongTap;
    SCREEN.drag          = &paramDrag;
    SCREEN.release       = &paramRelease;
    SCREEN.prev          = &paramPrev;
    SCREEN.next          = &paramNext;

    paramScreenShow();
}

void switchToChooserScreen() {
    SCREEN.currentScreen = SCREEN_CHOOSER;
    SCREEN.tap           = &chooserTap;
    SCREEN.long_tap      = &chooserLongTap;
    SCREEN.drag          = &chooserDrag;
    SCREEN.release       = &chooserRelease;
    SCREEN.prev          = &chooserPrev;
    SCREEN.next          = &chooserNext;

    chooserScreenShow();
}

void switchToGameScreen() {
    SCREEN.currentScreen = SCREEN_GAME;
    SCREEN.tap           = &gameTap;
    SCREEN.long_tap      = &gameLongTap;
    SCREEN.drag          = &gameDrag;
    SCREEN.release       = &gameRelease;
    SCREEN.prev          = &gamePrev;
    SCREEN.next          = &gameNext;

    gameScreenShow();
}

static bool setupAppCapabilities(bool *canInvertScreen) {
    const char *firmware_version = GetSoftwareVersion();
    const char *ptr = firmware_version ? strchr(firmware_version, '.') : NULL;
    int major = 0, minor = 0;

    *canInvertScreen = false;
    DBG("firmware='%s'", firmware_version ? firmware_version : "(null)");

    // Version string looks like "U632.6.8.1234". Use %d, not %i: %i parses
    // leading zeros as octal. If parsing fails (unknown device / format),
    // don't refuse to start — just run without optional features.
    if (!ptr || sscanf(ptr+1, "%d.%d", &major, &minor) != 2)
        return true;

    if (major < MIN_FW_MAJOR) {
        Message(ICON_WARNING, "", "This app only runs under firmware version " STR(MIN_FW_MAJOR) " or higher!", 2000);
        return false;
    }
    if ((major > 6 || (major == 6 && minor >= 8)) && IvSetAppCapability) {
        IvSetAppCapability(APP_CAPABILITY_SUPPORT_SCREEN_INVERSION);
        *canInvertScreen = true;
    }
    return true;
}

static void setupApp() {
    char *buf;
    DBG("setupApp: screen %dx%d", ScreenWidth(), ScreenHeight());
    SetPanelType(PANEL_ENABLED);
    DBG("setupApp: panel height %d", PanelHeight());
    stateInit();
    DBG("setupApp: stateInit ok");
    paramScreenInit();
    DBG("setupApp: paramScreenInit ok");
    chooserScreenInit();
    DBG("setupApp: chooserScreenInit ok");
    gameScreenInit();
    DBG("setupApp: gameScreenInit ok");
    buf = configGetItem("config_resume");
    DBG("setupApp: config_resume=%s", buf ? buf : "(null)");
    if (buf && strcmp(buf, "game") == 0 && gameResumeGame())
        switchToGameScreen();
    else
        switchToChooserScreen();
    DBG("setupApp: first screen shown");
}

void exitApp() {
    switch (SCREEN.currentScreen) {
        case SCREEN_GAME:
        case SCREEN_PARAMS:
            gameSerialise();
            break;
        case SCREEN_CHOOSER:
            chooserSerialise();
            break;
        default:
            break;
    }
    SCREEN.currentScreen = SCREEN_EXIT;
    stateFree();
    paramScreenFree();
    chooserScreenFree();
    gameScreenFree();
    CloseApp();
}

static int main_handler(int event_type, int param_one, int param_two) {
    static bool canInvertScreen = false;

    DBG("event %d (%d, %d)", event_type, param_one, param_two);

    if (event_type == EVT_INIT) {
        if (setupAppCapabilities(&canInvertScreen))
            setupApp();
        else {
            DBG("firmware check refused to start");
            CloseApp();
        }
    }
    else if (event_type == EVT_EXIT || (event_type == EVT_HIDE) ||
            (event_type == EVT_KEYPRESS && param_one == IV_KEY_HOME)) {
        exitApp();
    }
    else if (event_type == EVT_KEYPRESS && param_one == IV_KEY_PREV) {
        SCREEN.prev();
    }
    else if (event_type == EVT_KEYPRESS && param_one == IV_KEY_NEXT) {
        SCREEN.next();
    }
    else if (event_type == EVT_POINTERDOWN) {
        SCREEN.tap(param_one, param_two);
    }
    else if (event_type == EVT_POINTERLONG) {
        SCREEN.long_tap(param_one, param_two);
    }
    else if (event_type == EVT_POINTERDRAG) {
        SCREEN.drag(param_one, param_two);
    }
    else if (event_type == EVT_POINTERUP) {
        SCREEN.release(param_one, param_two);
    }
    else if (canInvertScreen && (event_type == EVT_SCREEN_INVERSION_MODE_CHANGED)) {
        FullUpdate();
    }
    return 0;
}

int main (int argc, char* argv[]) {
#ifdef PB_DEBUGLOG
    signal(SIGSEGV, dbg_signal);
    signal(SIGBUS, dbg_signal);
    signal(SIGILL, dbg_signal);
    signal(SIGABRT, dbg_signal);
    signal(SIGFPE, dbg_signal);
    DBG("---- main() reached, version " VERSION);
#endif
    InkViewMain(main_handler);
    return 0;
}

