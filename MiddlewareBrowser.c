// MiddlewareBrowser.c - the only file that knows both BrowserApi and the property functions.
// Build it into your property library, NOT into libWebKit.
#include "MiddlewareBrowser.h"

#include "BrowserApi.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

// Atomic, because keys and events come from other threads.
static BrowserHandle browserHandle;

// EDIT: pages that may call the methods below. Use https only.
static const char* const allowedOrigins[] = {
    "https://app.example.com",
};

// EDIT: middleware key -> DOM keyCode. Use the same VK_ values your HbbTV KeyEvent object gives.
static const struct { MiddlewareKey key; int keyCode; } keyMap[] = {
    { MIDDLEWARE_KEY_OK, 13 }, { MIDDLEWARE_KEY_LEFT, 37 }, { MIDDLEWARE_KEY_UP, 38 },
    { MIDDLEWARE_KEY_RIGHT, 39 }, { MIDDLEWARE_KEY_DOWN, 40 }, { MIDDLEWARE_KEY_BACK, 461 },
    { MIDDLEWARE_KEY_RED, 403 }, { MIDDLEWARE_KEY_GREEN, 404 }, { MIDDLEWARE_KEY_YELLOW, 405 },
    { MIDDLEWARE_KEY_BLUE, 406 }, { MIDDLEWARE_KEY_PLAY, 415 }, { MIDDLEWARE_KEY_PAUSE, 19 },
    { MIDDLEWARE_KEY_STOP, 413 },
};

// ---------- Methods a page can call ----------

// middleware.request("setVolume", "35")
static int setVolume(const char* payload, char* response, size_t responseSize)
{
    char* end = NULL;
    long volume;

    if (payload[0] < '0' || payload[0] > '9')
        return BROWSER_INVALID_PARAM;
    errno = 0;
    volume = strtol(payload, &end, 10);
    if (errno || *end || volume > 100)
        return BROWSER_INVALID_PARAM;
    snprintf(response, responseSize, "{}");
    return Middleware_SetVolume((int)volume) ? BROWSER_FAILED : BROWSER_OK;
}

// middleware.request("getChannel") -> {"channel":5}
static int getChannel(const char* payload, char* response, size_t responseSize)
{
    int channel = 0;

    (void)payload;
    if (Middleware_GetChannel(&channel))
        return BROWSER_FAILED;
    snprintf(response, responseSize, "{\"channel\":%d}", channel);
    return BROWSER_OK;
}

// EDIT: the complete list a page can reach, everything else is refused.
// One function per method. Never add a generic "call any function" method.
static const struct {
    const char* name;
    int (*run)(const char* payload, char* response, size_t responseSize);
} methods[] = {
    { "setVolume", setVolume },
    { "getChannel", getChannel },
};

// ---------- Browser -> middleware callbacks ----------

static void onPresent(void* context, const BrowserFrame* frame)
{
    const uint8_t* start = frame->pixels + (size_t)frame->dirtyY * (size_t)frame->stride + (size_t)frame->dirtyX * 4;

    (void)context;
    // The pixels are valid only in this function, Middleware_Blit must copy them.
    Middleware_Blit(start, frame->stride, frame->dirtyX, frame->dirtyY, frame->dirtyWidth, frame->dirtyHeight);
}

static void onRenderNeeded(void* context)
{
    (void)context;
    Middleware_PostRender(); // do not render here, it would return BROWSER_BUSY
}

static void onUnusedKey(int keyCode)
{
    size_t i;

    if (keyCode >= '0' && keyCode <= '9') {
        Middleware_HandleUnusedKey((MiddlewareKey)(MIDDLEWARE_KEY_0 + (keyCode - '0')));
        return;
    }
    for (i = 0; i < ARRAY_COUNT(keyMap); i++) {
        if (keyMap[i].keyCode == keyCode)
            Middleware_HandleUnusedKey(keyMap[i].key);
    }
}

static void onEvent(void* context, const BrowserEvent* event)
{
    (void)context;
    switch (event->type) {
    case BROWSER_EVENT_LOAD_STARTED:
        Middleware_ShowLoading(true);
        break;
    case BROWSER_EVENT_LOAD_FINISHED:
    case BROWSER_EVENT_LOAD_FAILED:
        Middleware_ShowLoading(false);
        break;
    case BROWSER_EVENT_KEY_RESULT:
        if (event->pressed && !event->handled)
            onUnusedKey(event->code);
        break;
    case BROWSER_EVENT_VIDEO_WINDOW:
        Middleware_SetVideoWindow(event->x, event->y, event->width, event->height);
        break;
    case BROWSER_EVENT_LOAD_COMMITTED:
    case BROWSER_EVENT_TITLE_CHANGED:
        break;
    }
}

static int onJsRequest(void* context, const char* method, const char* payload, char* response, size_t responseSize)
{
    size_t i;

    (void)context;
    for (i = 0; i < ARRAY_COUNT(methods); i++) {
        if (!strcmp(methods[i].name, method))
            return methods[i].run(payload, response, responseSize);
    }
    return BROWSER_DENIED;
}

// ---------- Middleware -> browser ----------

int MiddlewareBrowser_Open(const char* url, int width, int height)
{
    BrowserConfig config;
    BrowserHandle handle = 0;
    int result;

    if (__atomic_load_n(&browserHandle, __ATOMIC_ACQUIRE))
        return BROWSER_FAILED; // already open

    memset(&config, 0, sizeof(config));
    config.width = width;
    config.height = height;
    config.transparent = true;
    config.enableJavaScript = true;
    config.enableLocalStorage = true;
    config.userAgent = NULL;   // EDIT: your HbbTV user agent
    config.storagePath = NULL; // EDIT: folder for localStorage
    config.allowedOrigins = allowedOrigins;
    config.allowedOriginCount = ARRAY_COUNT(allowedOrigins);
    config.callbacks.onPresent = onPresent;
    config.callbacks.onRenderNeeded = onRenderNeeded;
    config.callbacks.onEvent = onEvent;
    config.callbacks.onJsRequest = onJsRequest;

    result = Browser_Create(&config, &handle);
    if (result != BROWSER_OK)
        return result;

    result = Browser_LoadUrl(handle, url);
    if (result != BROWSER_OK) {
        Browser_Destroy(&handle);
        return result;
    }
    __atomic_store_n(&browserHandle, handle, __ATOMIC_RELEASE);
    return BROWSER_OK;
}

// BROWSER_BUSY = called from a browser callback, post it to the main loop instead.
int MiddlewareBrowser_Close(void)
{
    BrowserHandle handle = __atomic_load_n(&browserHandle, __ATOMIC_ACQUIRE);
    int result = Browser_Destroy(&handle);

    if (result == BROWSER_OK)
        __atomic_store_n(&browserHandle, 0, __ATOMIC_RELEASE);
    return result;
}

int MiddlewareBrowser_Render(void)
{
    return Browser_Render(__atomic_load_n(&browserHandle, __ATOMIC_ACQUIRE));
}

int MiddlewareBrowser_SendKey(MiddlewareKey key, bool pressed, bool repeat)
{
    BrowserKey browserKey;
    char text[2] = { 0, 0 };
    size_t i;

    memset(&browserKey, 0, sizeof(browserKey));
    if (key >= MIDDLEWARE_KEY_0 && key <= MIDDLEWARE_KEY_9) {
        text[0] = (char)('0' + (key - MIDDLEWARE_KEY_0));
        browserKey.keyCode = text[0];
        browserKey.text = text;
    }
    for (i = 0; i < ARRAY_COUNT(keyMap); i++) {
        if (keyMap[i].key == key)
            browserKey.keyCode = keyMap[i].keyCode;
    }
    if (!browserKey.keyCode)
        return BROWSER_DENIED; // not a page key, handle it in the middleware

    browserKey.pressed = pressed;
    browserKey.repeat = repeat;
    return Browser_SendKey(__atomic_load_n(&browserHandle, __ATOMIC_ACQUIRE), &browserKey);
}

int MiddlewareBrowser_NotifyPage(const char* name, const char* json)
{
    return Browser_SendEvent(__atomic_load_n(&browserHandle, __ATOMIC_ACQUIRE), name, json);
}
