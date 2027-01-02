// config.h - build configuration of the middleware (property) code.
//
// This is NOT the config.h of WebKit and it includes nothing from WebKit.
// Keep it in the middleware folder and include it first in every middleware .c/.cpp file:
//     #include "config.h"
// Every value can be changed from the build, for example -DMIDDLEWARE_SCREEN_WIDTH=1920
#ifndef Middleware_config_h
#define Middleware_config_h

// A WebKit config.h was included before this one: the include path is wrong.
#if defined(WTF_PLATFORM_GUARD_AGAINST_INDIRECT_INCLUSION) || defined(WTF_EXPORT_PRIVATE)
#error "WebKit config.h is included in middleware code. Remove the WebKit source folders from the include path."
#endif

// ---------- System ----------

// strnlen, strdup, pthread and others with -std=c99. Must come before any system header.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// ---------- Features (1 = on, 0 = off) ----------

#ifndef MIDDLEWARE_ENABLE_JAVASCRIPT
#define MIDDLEWARE_ENABLE_JAVASCRIPT 1
#endif

#ifndef MIDDLEWARE_ENABLE_LOCAL_STORAGE
#define MIDDLEWARE_ENABLE_LOCAL_STORAGE 1
#endif

// Video plane is visible behind the page
#ifndef MIDDLEWARE_TRANSPARENT_BROWSER
#define MIDDLEWARE_TRANSPARENT_BROWSER 1
#endif

// window.middleware for the allowed origins. 0 = no page can call the middleware
#ifndef MIDDLEWARE_ENABLE_JS_BRIDGE
#define MIDDLEWARE_ENABLE_JS_BRIDGE 1
#endif

// ---------- Values ----------

// EDIT: your HbbTV user agent, NULL = default of the browser
#ifndef MIDDLEWARE_USER_AGENT
#define MIDDLEWARE_USER_AGENT NULL
#endif

// EDIT: writable folder for localStorage, NULL = lost when the browser closes
#ifndef MIDDLEWARE_STORAGE_PATH
#define MIDDLEWARE_STORAGE_PATH NULL
#endif

// EDIT: pages that may use window.middleware, exact origins, https only, separated by commas
#ifndef MIDDLEWARE_ALLOWED_ORIGINS
#define MIDDLEWARE_ALLOWED_ORIGINS "https://app.example.com"
#endif

// Graphics plane
#ifndef MIDDLEWARE_SCREEN_WIDTH
#define MIDDLEWARE_SCREEN_WIDTH 1280
#endif
#ifndef MIDDLEWARE_SCREEN_HEIGHT
#define MIDDLEWARE_SCREEN_HEIGHT 720
#endif

#endif
