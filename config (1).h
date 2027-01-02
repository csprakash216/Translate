// config.h - full configuration header of the middleware (property) code.
//
// This is NOT the config.h of WebKit and it has no WebKit code in it. It gives the same checks:
//     #if PLATFORM(STB) && ENABLE(HBBTV)
//     #if USE(CAIRO) || HAVE(PTHREAD)
//     #if OS(LINUX) && CPU(ARM) && COMPILER(GCC)
//
// Keep it in the middleware folder and include it first in every middleware .c/.cpp file:
//     #include "config.h"
//
// Values: 1 = on, 0 = off. There are three ways to set them, the first one wins:
//   1. Compiler option, for example -DENABLE_HBBTV=0
//   2. cmakeconfig.h of your WebKit build: -DMIDDLEWARE_USE_CMAKECONFIG=1 -I<WebKit build folder>
//      It is a generated list of 0/1 values, so ENABLE and USE always match your browser.
//      Delete -D options that are also in cmakeconfig.h, or the compiler warns about a redefinition.
//   3. The defaults in this file
//
// A name that is not defined counts as 0. Build with -Wundef to find typing mistakes.
#ifndef Middleware_config_h
#define Middleware_config_h

#if defined(WTF_EXPORT_PRIVATE) || defined(PLATFORM) || defined(USE) || defined(ENABLE)
#error "WebKit headers are included before the middleware config.h. Check the include order and the include path."
#endif

// strnlen, strdup, pthread and others with -std=c99. Must come before any system header.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif

#if defined(MIDDLEWARE_USE_CMAKECONFIG) && MIDDLEWARE_USE_CMAKECONFIG
#include "cmakeconfig.h"
#endif

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// ==================== Check macros ====================

#undef HAVE
#undef OS
#undef CPU
#undef COMPILER
#define PLATFORM(NAME) (PLATFORM_##NAME + 0)
#define USE(NAME) (USE_##NAME + 0)
#define ENABLE(NAME) (ENABLE_##NAME + 0)
#define HAVE(NAME) (HAVE_##NAME + 0)
#define OS(NAME) (OS_##NAME + 0)
#define CPU(NAME) (CPU_##NAME + 0)
#define COMPILER(NAME) (COMPILER_##NAME + 0)

// ==================== COMPILER (found automatically) ====================

#ifndef COMPILER_CLANG
#if defined(__clang__)
#define COMPILER_CLANG 1
#else
#define COMPILER_CLANG 0
#endif
#endif
#ifndef COMPILER_GCC
#if defined(__GNUC__) && !defined(__clang__)
#define COMPILER_GCC 1
#else
#define COMPILER_GCC 0
#endif
#endif
#ifndef COMPILER_GCC_COMPATIBLE
#if defined(__GNUC__)
#define COMPILER_GCC_COMPATIBLE 1
#else
#define COMPILER_GCC_COMPATIBLE 0
#endif
#endif
#ifndef COMPILER_MSVC
#if defined(_MSC_VER)
#define COMPILER_MSVC 1
#else
#define COMPILER_MSVC 0
#endif
#endif

// ==================== OS (found automatically) ====================

#ifndef OS_ANDROID
#if defined(__ANDROID__)
#define OS_ANDROID 1
#else
#define OS_ANDROID 0
#endif
#endif
#ifndef OS_LINUX
#if defined(__linux__)
#define OS_LINUX 1
#else
#define OS_LINUX 0
#endif
#endif
#ifndef OS_WINDOWS
#if defined(_WIN32)
#define OS_WINDOWS 1
#else
#define OS_WINDOWS 0
#endif
#endif
#ifndef OS_DARWIN
#if defined(__APPLE__)
#define OS_DARWIN 1
#else
#define OS_DARWIN 0
#endif
#endif
#ifndef OS_UNIX
#if defined(__unix__) || defined(__APPLE__)
#define OS_UNIX 1
#else
#define OS_UNIX 0
#endif
#endif

// ==================== CPU (found automatically) ====================

#ifndef CPU_ARM64
#if defined(__aarch64__)
#define CPU_ARM64 1
#else
#define CPU_ARM64 0
#endif
#endif
#ifndef CPU_ARM
#if defined(__arm__)
#define CPU_ARM 1
#else
#define CPU_ARM 0
#endif
#endif
#ifndef CPU_ARM_THUMB2
#if defined(__thumb2__)
#define CPU_ARM_THUMB2 1
#else
#define CPU_ARM_THUMB2 0
#endif
#endif
#ifndef CPU_ARM_NEON
#if defined(__ARM_NEON__) || defined(__ARM_NEON)
#define CPU_ARM_NEON 1
#else
#define CPU_ARM_NEON 0
#endif
#endif
#ifndef CPU_ARM_HARDFP
#if defined(__ARM_PCS_VFP)
#define CPU_ARM_HARDFP 1
#else
#define CPU_ARM_HARDFP 0
#endif
#endif
#ifndef CPU_MIPS
#if defined(__mips__)
#define CPU_MIPS 1
#else
#define CPU_MIPS 0
#endif
#endif
#ifndef CPU_X86
#if defined(__i386__)
#define CPU_X86 1
#else
#define CPU_X86 0
#endif
#endif
#ifndef CPU_X86_64
#if defined(__x86_64__)
#define CPU_X86_64 1
#else
#define CPU_X86_64 0
#endif
#endif
#ifndef CPU_BIG_ENDIAN
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define CPU_BIG_ENDIAN 1
#else
#define CPU_BIG_ENDIAN 0
#endif
#endif
#ifndef CPU_LITTLE_ENDIAN
#if !CPU_BIG_ENDIAN
#define CPU_LITTLE_ENDIAN 1
#else
#define CPU_LITTLE_ENDIAN 0
#endif
#endif
#ifndef CPU_ADDRESS64
#if UINTPTR_MAX > 0xFFFFFFFFu
#define CPU_ADDRESS64 1
#else
#define CPU_ADDRESS64 0
#endif
#endif
#ifndef CPU_ADDRESS32
#if !CPU_ADDRESS64
#define CPU_ADDRESS32 1
#else
#define CPU_ADDRESS32 0
#endif
#endif

// ==================== HAVE (functions and headers of the system) ====================

#ifndef HAVE_ERRNO_H
#if OS_UNIX
#define HAVE_ERRNO_H 1
#else
#define HAVE_ERRNO_H 0
#endif
#endif
#ifndef HAVE_STRINGS_H
#if OS_UNIX
#define HAVE_STRINGS_H 1
#else
#define HAVE_STRINGS_H 0
#endif
#endif
#ifndef HAVE_SYS_TIME_H
#if OS_UNIX
#define HAVE_SYS_TIME_H 1
#else
#define HAVE_SYS_TIME_H 0
#endif
#endif
#ifndef HAVE_UNISTD_H
#if OS_UNIX
#define HAVE_UNISTD_H 1
#else
#define HAVE_UNISTD_H 0
#endif
#endif
#ifndef HAVE_PTHREAD
#if OS_UNIX
#define HAVE_PTHREAD 1
#else
#define HAVE_PTHREAD 0
#endif
#endif
#ifndef HAVE_MMAP
#if OS_UNIX
#define HAVE_MMAP 1
#else
#define HAVE_MMAP 0
#endif
#endif
#ifndef HAVE_DLFCN_H
#if OS_UNIX
#define HAVE_DLFCN_H 1
#else
#define HAVE_DLFCN_H 0
#endif
#endif
#ifndef HAVE_PTHREAD_SETNAME_NP
#if OS_LINUX
#define HAVE_PTHREAD_SETNAME_NP 1
#else
#define HAVE_PTHREAD_SETNAME_NP 0
#endif
#endif
#ifndef HAVE_EPOLL
#if OS_LINUX
#define HAVE_EPOLL 1
#else
#define HAVE_EPOLL 0
#endif
#endif
#ifndef HAVE_SYS_EVENTFD_H
#if OS_LINUX
#define HAVE_SYS_EVENTFD_H 1
#else
#define HAVE_SYS_EVENTFD_H 0
#endif
#endif

// ==================== PLATFORM ====================

// EDIT: add your platform names. Set to 1 what your box is.
#ifndef PLATFORM_STB
#define PLATFORM_STB 1
#endif
#ifndef PLATFORM_GTK
#define PLATFORM_GTK 0
#endif
#ifndef PLATFORM_WPE
#define PLATFORM_WPE 0
#endif
#ifndef PLATFORM_WIN
#define PLATFORM_WIN 0
#endif
#ifndef PLATFORM_COCOA
#define PLATFORM_COCOA 0
#endif
#ifndef PLATFORM_MAC
#define PLATFORM_MAC 0
#endif

// ==================== USE (libraries) ====================

// EDIT, or use cmakeconfig.h: same values as your WebKit build.
#ifndef USE_ANGLE
#define USE_ANGLE 0
#endif
#ifndef USE_ANGLE_WEBGL
#define USE_ANGLE_WEBGL 0
#endif
#ifndef USE_ATK
#define USE_ATK 0
#endif
#ifndef USE_AVIF
#define USE_AVIF 0
#endif
#ifndef USE_CAIRO
#define USE_CAIRO 1
#endif
#ifndef USE_CAPSTONE
#define USE_CAPSTONE 0
#endif
#ifndef USE_CF
#define USE_CF 0
#endif
#ifndef USE_COORDINATED_GRAPHICS
#define USE_COORDINATED_GRAPHICS 0
#endif
#ifndef USE_CURL
#define USE_CURL 0
#endif
#ifndef USE_EGL
#define USE_EGL 0
#endif
#ifndef USE_EXTERNAL_HOLEPUNCH
#define USE_EXTERNAL_HOLEPUNCH 0
#endif
#ifndef USE_FREETYPE
#define USE_FREETYPE 1
#endif
#ifndef USE_GCRYPT
#define USE_GCRYPT 0
#endif
#ifndef USE_GLIB
#define USE_GLIB 0
#endif
#ifndef USE_GLX
#define USE_GLX 0
#endif
#ifndef USE_GRAPHICS_LAYER_TEXTURE_MAPPER
#define USE_GRAPHICS_LAYER_TEXTURE_MAPPER 0
#endif
#ifndef USE_GSTREAMER
#define USE_GSTREAMER 0
#endif
#ifndef USE_GSTREAMER_HOLEPUNCH
#define USE_GSTREAMER_HOLEPUNCH 0
#endif
#ifndef USE_GTK4
#define USE_GTK4 0
#endif
#ifndef USE_HARFBUZZ
#define USE_HARFBUZZ 1
#endif
#ifndef USE_ICU_UNICODE
#define USE_ICU_UNICODE 0
#endif
#ifndef USE_INSPECTOR_SOCKET_SERVER
#define USE_INSPECTOR_SOCKET_SERVER 0
#endif
#ifndef USE_JOURNALD
#define USE_JOURNALD 0
#endif
#ifndef USE_LCMS
#define USE_LCMS 0
#endif
#ifndef USE_LIBEPOXY
#define USE_LIBEPOXY 0
#endif
#ifndef USE_LIBHYPHEN
#define USE_LIBHYPHEN 0
#endif
#ifndef USE_LIBNOTIFY
#define USE_LIBNOTIFY 0
#endif
#ifndef USE_LIBSECRET
#define USE_LIBSECRET 0
#endif
#ifndef USE_LIBWPE
#define USE_LIBWPE 0
#endif
#ifndef USE_MANETTE
#define USE_MANETTE 0
#endif
#ifndef USE_MEDIA_FOUNDATION
#define USE_MEDIA_FOUNDATION 0
#endif
#ifndef USE_NICOSIA
#define USE_NICOSIA 0
#endif
#ifndef USE_OPENGL
#define USE_OPENGL 0
#endif
#ifndef USE_OPENGL_ES
#define USE_OPENGL_ES 0
#endif
#ifndef USE_OPENGL_OR_ES
#define USE_OPENGL_OR_ES 0
#endif
#ifndef USE_OPENJPEG
#define USE_OPENJPEG 0
#endif
#ifndef USE_OPENSSL
#define USE_OPENSSL 0
#endif
#ifndef USE_OPENXR
#define USE_OPENXR 0
#endif
#ifndef USE_SOUP
#define USE_SOUP 0
#endif
#ifndef USE_SOUP2
#define USE_SOUP2 0
#endif
#ifndef USE_SYSTEMD
#define USE_SYSTEMD 0
#endif
#ifndef USE_TEXTURE_MAPPER
#define USE_TEXTURE_MAPPER 0
#endif
#ifndef USE_TEXTURE_MAPPER_GL
#define USE_TEXTURE_MAPPER_GL 0
#endif
#ifndef USE_TILED_BACKING_STORE
#define USE_TILED_BACKING_STORE 0
#endif
#ifndef USE_UNIX_DOMAIN_SOCKETS
#define USE_UNIX_DOMAIN_SOCKETS 0
#endif
#ifndef USE_WEBP
#define USE_WEBP 0
#endif
#ifndef USE_WOFF2
#define USE_WOFF2 0
#endif
#ifndef USE_WPE_RENDERER
#define USE_WPE_RENDERER 0
#endif
#ifndef USE_XDGMIME
#define USE_XDGMIME 0
#endif

// ==================== ENABLE: middleware ====================

#ifndef ENABLE_HBBTV
#define ENABLE_HBBTV 1
#endif
#ifndef ENABLE_JAVASCRIPT
#define ENABLE_JAVASCRIPT 1
#endif
#ifndef ENABLE_LOCAL_STORAGE
#define ENABLE_LOCAL_STORAGE 1
#endif
// Video plane is visible behind the page
#ifndef ENABLE_TRANSPARENT_BROWSER
#define ENABLE_TRANSPARENT_BROWSER 1
#endif
// window.middleware for the allowed origins. 0 = no page can call the middleware
#ifndef ENABLE_JS_BRIDGE
#define ENABLE_JS_BRIDGE 1
#endif

// ==================== ENABLE: WebKit features ====================

// EDIT, or use cmakeconfig.h. These are the WebKit 2.34 time frame defaults, your box can differ.
#ifndef ENABLE_3D_TRANSFORMS
#define ENABLE_3D_TRANSFORMS 1
#endif
#ifndef ENABLE_ACCESSIBILITY
#define ENABLE_ACCESSIBILITY 1
#endif
#ifndef ENABLE_ACCESSIBILITY_ISOLATED_TREE
#define ENABLE_ACCESSIBILITY_ISOLATED_TREE 0
#endif
#ifndef ENABLE_API_TESTS
#define ENABLE_API_TESTS 0
#endif
#ifndef ENABLE_APPLE_PAY
#define ENABLE_APPLE_PAY 0
#endif
#ifndef ENABLE_APPLE_PAY_SESSION_V9
#define ENABLE_APPLE_PAY_SESSION_V9 0
#endif
#ifndef ENABLE_APPLICATION_MANIFEST
#define ENABLE_APPLICATION_MANIFEST 0
#endif
#ifndef ENABLE_ASYNC_SCROLLING
#define ENABLE_ASYNC_SCROLLING 0
#endif
#ifndef ENABLE_ATTACHMENT_ELEMENT
#define ENABLE_ATTACHMENT_ELEMENT 0
#endif
#ifndef ENABLE_AUTOCAPITALIZE
#define ENABLE_AUTOCAPITALIZE 0
#endif
#ifndef ENABLE_AVF_CAPTIONS
#define ENABLE_AVF_CAPTIONS 0
#endif
#ifndef ENABLE_BUBBLEWRAP_SANDBOX
#define ENABLE_BUBBLEWRAP_SANDBOX 0
#endif
#ifndef ENABLE_CACHE_PARTITIONING
#define ENABLE_CACHE_PARTITIONING 0
#endif
#ifndef ENABLE_CHANNEL_MESSAGING
#define ENABLE_CHANNEL_MESSAGING 1
#endif
#ifndef ENABLE_COG
#define ENABLE_COG 0
#endif
#ifndef ENABLE_CONTENT_EXTENSIONS
#define ENABLE_CONTENT_EXTENSIONS 0
#endif
#ifndef ENABLE_CONTENT_FILTERING
#define ENABLE_CONTENT_FILTERING 0
#endif
#ifndef ENABLE_CONTEXT_MENUS
#define ENABLE_CONTEXT_MENUS 1
#endif
#ifndef ENABLE_CORE_IMAGE_ACCELERATED_FILTER_RENDER
#define ENABLE_CORE_IMAGE_ACCELERATED_FILTER_RENDER 0
#endif
#ifndef ENABLE_CSS3_TEXT
#define ENABLE_CSS3_TEXT 0
#endif
#ifndef ENABLE_CSS_BOX_DECORATION_BREAK
#define ENABLE_CSS_BOX_DECORATION_BREAK 1
#endif
#ifndef ENABLE_CSS_COMPOSITING
#define ENABLE_CSS_COMPOSITING 1
#endif
#ifndef ENABLE_CSS_CONIC_GRADIENTS
#define ENABLE_CSS_CONIC_GRADIENTS 0
#endif
#ifndef ENABLE_CSS_DEVICE_ADAPTATION
#define ENABLE_CSS_DEVICE_ADAPTATION 0
#endif
#ifndef ENABLE_CSS_IMAGE_RESOLUTION
#define ENABLE_CSS_IMAGE_RESOLUTION 0
#endif
#ifndef ENABLE_CSS_PAINTING_API
#define ENABLE_CSS_PAINTING_API 0
#endif
#ifndef ENABLE_CSS_SELECTORS_LEVEL4
#define ENABLE_CSS_SELECTORS_LEVEL4 1
#endif
#ifndef ENABLE_CSS_TRAILING_WORD
#define ENABLE_CSS_TRAILING_WORD 0
#endif
#ifndef ENABLE_CSS_TYPED_OM
#define ENABLE_CSS_TYPED_OM 0
#endif
#ifndef ENABLE_CURSOR_VISIBILITY
#define ENABLE_CURSOR_VISIBILITY 0
#endif
#ifndef ENABLE_C_LOOP
#define ENABLE_C_LOOP 0
#endif
#ifndef ENABLE_DARK_MODE_CSS
#define ENABLE_DARK_MODE_CSS 0
#endif
#ifndef ENABLE_DATACUE_VALUE
#define ENABLE_DATACUE_VALUE 0
#endif
#ifndef ENABLE_DATALIST_ELEMENT
#define ENABLE_DATALIST_ELEMENT 0
#endif
#ifndef ENABLE_DEVELOPER_MODE
#define ENABLE_DEVELOPER_MODE 0
#endif
#ifndef ENABLE_DEVICE_ORIENTATION
#define ENABLE_DEVICE_ORIENTATION 0
#endif
#ifndef ENABLE_DFG_JIT
#define ENABLE_DFG_JIT 0
#endif
#ifndef ENABLE_DOWNLOAD_ATTRIBUTE
#define ENABLE_DOWNLOAD_ATTRIBUTE 0
#endif
#ifndef ENABLE_DRAG_SUPPORT
#define ENABLE_DRAG_SUPPORT 0
#endif
#ifndef ENABLE_ENCRYPTED_MEDIA
#define ENABLE_ENCRYPTED_MEDIA 0
#endif
#ifndef ENABLE_EXPERIMENTAL_FEATURES
#define ENABLE_EXPERIMENTAL_FEATURES 0
#endif
#ifndef ENABLE_FILTERS_LEVEL_2
#define ENABLE_FILTERS_LEVEL_2 0
#endif
#ifndef ENABLE_FTL_JIT
#define ENABLE_FTL_JIT 0
#endif
#ifndef ENABLE_FTPDIR
#define ENABLE_FTPDIR 1
#endif
#ifndef ENABLE_FULLSCREEN_API
#define ENABLE_FULLSCREEN_API 1
#endif
#ifndef ENABLE_GAMEPAD
#define ENABLE_GAMEPAD 0
#endif
#ifndef ENABLE_GEOLOCATION
#define ENABLE_GEOLOCATION 1
#endif
#ifndef ENABLE_GLES2
#define ENABLE_GLES2 0
#endif
#ifndef ENABLE_GPU_PROCESS
#define ENABLE_GPU_PROCESS 0
#endif
#ifndef ENABLE_GTKDOC
#define ENABLE_GTKDOC 0
#endif
#ifndef ENABLE_INPUT_TYPE_COLOR
#define ENABLE_INPUT_TYPE_COLOR 0
#endif
#ifndef ENABLE_INPUT_TYPE_DATE
#define ENABLE_INPUT_TYPE_DATE 0
#endif
#ifndef ENABLE_INPUT_TYPE_DATETIMELOCAL
#define ENABLE_INPUT_TYPE_DATETIMELOCAL 0
#endif
#ifndef ENABLE_INPUT_TYPE_MONTH
#define ENABLE_INPUT_TYPE_MONTH 0
#endif
#ifndef ENABLE_INPUT_TYPE_TIME
#define ENABLE_INPUT_TYPE_TIME 0
#endif
#ifndef ENABLE_INPUT_TYPE_WEEK
#define ENABLE_INPUT_TYPE_WEEK 0
#endif
#ifndef ENABLE_INSPECTOR_ALTERNATE_DISPATCHERS
#define ENABLE_INSPECTOR_ALTERNATE_DISPATCHERS 0
#endif
#ifndef ENABLE_INSPECTOR_EXTENSIONS
#define ENABLE_INSPECTOR_EXTENSIONS 0
#endif
#ifndef ENABLE_INSPECTOR_TELEMETRY
#define ENABLE_INSPECTOR_TELEMETRY 0
#endif
#ifndef ENABLE_INTERSECTION_OBSERVER
#define ENABLE_INTERSECTION_OBSERVER 1
#endif
#ifndef ENABLE_INTROSPECTION
#define ENABLE_INTROSPECTION 0
#endif
#ifndef ENABLE_IOS_GESTURE_EVENTS
#define ENABLE_IOS_GESTURE_EVENTS 0
#endif
#ifndef ENABLE_IOS_TOUCH_EVENTS
#define ENABLE_IOS_TOUCH_EVENTS 0
#endif
#ifndef ENABLE_JIT
#define ENABLE_JIT 0
#endif
#ifndef ENABLE_LAYOUT_FORMATTING_CONTEXT
#define ENABLE_LAYOUT_FORMATTING_CONTEXT 0
#endif
#ifndef ENABLE_LEGACY_CUSTOM_PROTOCOL_MANAGER
#define ENABLE_LEGACY_CUSTOM_PROTOCOL_MANAGER 0
#endif
#ifndef ENABLE_LEGACY_ENCRYPTED_MEDIA
#define ENABLE_LEGACY_ENCRYPTED_MEDIA 0
#endif
#ifndef ENABLE_LETTERPRESS
#define ENABLE_LETTERPRESS 0
#endif
#ifndef ENABLE_MAC_GESTURE_EVENTS
#define ENABLE_MAC_GESTURE_EVENTS 0
#endif
#ifndef ENABLE_MATHML
#define ENABLE_MATHML 1
#endif
#ifndef ENABLE_MEDIA_CAPTURE
#define ENABLE_MEDIA_CAPTURE 0
#endif
#ifndef ENABLE_MEDIA_CONTROLS_SCRIPT
#define ENABLE_MEDIA_CONTROLS_SCRIPT 1
#endif
#ifndef ENABLE_MEDIA_SOURCE
#define ENABLE_MEDIA_SOURCE 0
#endif
#ifndef ENABLE_MEDIA_STATISTICS
#define ENABLE_MEDIA_STATISTICS 0
#endif
#ifndef ENABLE_MEDIA_STREAM
#define ENABLE_MEDIA_STREAM 0
#endif
#ifndef ENABLE_MEMORY_SAMPLER
#define ENABLE_MEMORY_SAMPLER 0
#endif
#ifndef ENABLE_MHTML
#define ENABLE_MHTML 0
#endif
#ifndef ENABLE_MINIBROWSER
#define ENABLE_MINIBROWSER 0
#endif
#ifndef ENABLE_MOUSE_CURSOR_SCALE
#define ENABLE_MOUSE_CURSOR_SCALE 0
#endif
#ifndef ENABLE_NAVIGATOR_STANDALONE
#define ENABLE_NAVIGATOR_STANDALONE 0
#endif
#ifndef ENABLE_NETSCAPE_PLUGIN_API
#define ENABLE_NETSCAPE_PLUGIN_API 1
#endif
#ifndef ENABLE_NETWORK_CACHE_SPECULATIVE_REVALIDATION
#define ENABLE_NETWORK_CACHE_SPECULATIVE_REVALIDATION 0
#endif
#ifndef ENABLE_NETWORK_CACHE_STALE_WHILE_REVALIDATE
#define ENABLE_NETWORK_CACHE_STALE_WHILE_REVALIDATE 0
#endif
#ifndef ENABLE_NOTIFICATIONS
#define ENABLE_NOTIFICATIONS 1
#endif
#ifndef ENABLE_OFFSCREEN_CANVAS
#define ENABLE_OFFSCREEN_CANVAS 0
#endif
#ifndef ENABLE_OFFSCREEN_CANVAS_IN_WORKERS
#define ENABLE_OFFSCREEN_CANVAS_IN_WORKERS 0
#endif
#ifndef ENABLE_ORIENTATION_EVENTS
#define ENABLE_ORIENTATION_EVENTS 0
#endif
#ifndef ENABLE_OVERFLOW_SCROLLING_TOUCH
#define ENABLE_OVERFLOW_SCROLLING_TOUCH 0
#endif
#ifndef ENABLE_PAYMENT_REQUEST
#define ENABLE_PAYMENT_REQUEST 0
#endif
#ifndef ENABLE_PDFKIT_PLUGIN
#define ENABLE_PDFKIT_PLUGIN 0
#endif
#ifndef ENABLE_PERIODIC_MEMORY_MONITOR
#define ENABLE_PERIODIC_MEMORY_MONITOR 0
#endif
#ifndef ENABLE_PICTURE_IN_PICTURE_API
#define ENABLE_PICTURE_IN_PICTURE_API 0
#endif
#ifndef ENABLE_PLUGIN_PROCESS
#define ENABLE_PLUGIN_PROCESS 0
#endif
#ifndef ENABLE_POINTER_LOCK
#define ENABLE_POINTER_LOCK 0
#endif
#ifndef ENABLE_PUBLIC_SUFFIX_LIST
#define ENABLE_PUBLIC_SUFFIX_LIST 1
#endif
#ifndef ENABLE_QUARTZ_TARGET
#define ENABLE_QUARTZ_TARGET 0
#endif
#ifndef ENABLE_REMOTE_INSPECTOR
#define ENABLE_REMOTE_INSPECTOR 1
#endif
#ifndef ENABLE_RESIZE_OBSERVER
#define ENABLE_RESIZE_OBSERVER 1
#endif
#ifndef ENABLE_RESOLUTION_MEDIA_QUERY
#define ENABLE_RESOLUTION_MEDIA_QUERY 0
#endif
#ifndef ENABLE_RESOURCE_LOAD_STATISTICS
#define ENABLE_RESOURCE_LOAD_STATISTICS 0
#endif
#ifndef ENABLE_RESOURCE_USAGE
#define ENABLE_RESOURCE_USAGE 0
#endif
#ifndef ENABLE_RUBBER_BANDING
#define ENABLE_RUBBER_BANDING 0
#endif
#ifndef ENABLE_SAMPLING_PROFILER
#define ENABLE_SAMPLING_PROFILER 0
#endif
#ifndef ENABLE_SANDBOX_EXTENSIONS
#define ENABLE_SANDBOX_EXTENSIONS 0
#endif
#ifndef ENABLE_SERVER_PRECONNECT
#define ENABLE_SERVER_PRECONNECT 0
#endif
#ifndef ENABLE_SERVICE_CONTROLS
#define ENABLE_SERVICE_CONTROLS 0
#endif
#ifndef ENABLE_SERVICE_WORKER
#define ENABLE_SERVICE_WORKER 0
#endif
#ifndef ENABLE_SHAREABLE_RESOURCE
#define ENABLE_SHAREABLE_RESOURCE 0
#endif
#ifndef ENABLE_SMOOTH_SCROLLING
#define ENABLE_SMOOTH_SCROLLING 1
#endif
#ifndef ENABLE_SPEECH_SYNTHESIS
#define ENABLE_SPEECH_SYNTHESIS 0
#endif
#ifndef ENABLE_SPELLCHECK
#define ENABLE_SPELLCHECK 0
#endif
#ifndef ENABLE_TELEPHONE_NUMBER_DETECTION
#define ENABLE_TELEPHONE_NUMBER_DETECTION 0
#endif
#ifndef ENABLE_TEXT_AUTOSIZING
#define ENABLE_TEXT_AUTOSIZING 0
#endif
#ifndef ENABLE_THUNDER
#define ENABLE_THUNDER 0
#endif
#ifndef ENABLE_TLS_DEBUG
#define ENABLE_TLS_DEBUG 0
#endif
#ifndef ENABLE_TOUCH_EVENTS
#define ENABLE_TOUCH_EVENTS 0
#endif
#ifndef ENABLE_TOUCH_SLIDER
#define ENABLE_TOUCH_SLIDER 0
#endif
#ifndef ENABLE_UNIFIED_BUILDS
#define ENABLE_UNIFIED_BUILDS 0
#endif
#ifndef ENABLE_USER_MESSAGE_HANDLERS
#define ENABLE_USER_MESSAGE_HANDLERS 1
#endif
#ifndef ENABLE_VARIATION_FONTS
#define ENABLE_VARIATION_FONTS 0
#endif
#ifndef ENABLE_VIDEO
#define ENABLE_VIDEO 1
#endif
#ifndef ENABLE_VIDEO_PRESENTATION_MODE
#define ENABLE_VIDEO_PRESENTATION_MODE 0
#endif
#ifndef ENABLE_VIDEO_USES_ELEMENT_FULLSCREEN
#define ENABLE_VIDEO_USES_ELEMENT_FULLSCREEN 1
#endif
#ifndef ENABLE_WAYLAND_TARGET
#define ENABLE_WAYLAND_TARGET 0
#endif
#ifndef ENABLE_WEBASSEMBLY
#define ENABLE_WEBASSEMBLY 0
#endif
#ifndef ENABLE_WEBASSEMBLY_B3JIT
#define ENABLE_WEBASSEMBLY_B3JIT 0
#endif
#ifndef ENABLE_WEBDRIVER
#define ENABLE_WEBDRIVER 0
#endif
#ifndef ENABLE_WEBDRIVER_KEYBOARD_INTERACTIONS
#define ENABLE_WEBDRIVER_KEYBOARD_INTERACTIONS 0
#endif
#ifndef ENABLE_WEBDRIVER_MOUSE_INTERACTIONS
#define ENABLE_WEBDRIVER_MOUSE_INTERACTIONS 0
#endif
#ifndef ENABLE_WEBDRIVER_TOUCH_INTERACTIONS
#define ENABLE_WEBDRIVER_TOUCH_INTERACTIONS 0
#endif
#ifndef ENABLE_WEBDRIVER_WHEEL_INTERACTIONS
#define ENABLE_WEBDRIVER_WHEEL_INTERACTIONS 0
#endif
#ifndef ENABLE_WEBGL
#define ENABLE_WEBGL 1
#endif
#ifndef ENABLE_WEBGL2
#define ENABLE_WEBGL2 0
#endif
#ifndef ENABLE_WEBXR
#define ENABLE_WEBXR 0
#endif
#ifndef ENABLE_WEB_API_STATISTICS
#define ENABLE_WEB_API_STATISTICS 0
#endif
#ifndef ENABLE_WEB_AUDIO
#define ENABLE_WEB_AUDIO 1
#endif
#ifndef ENABLE_WEB_AUTHN
#define ENABLE_WEB_AUTHN 0
#endif
#ifndef ENABLE_WEB_CRYPTO
#define ENABLE_WEB_CRYPTO 1
#endif
#ifndef ENABLE_WEB_RTC
#define ENABLE_WEB_RTC 0
#endif
#ifndef ENABLE_WIRELESS_PLAYBACK_TARGET
#define ENABLE_WIRELESS_PLAYBACK_TARGET 0
#endif
#ifndef ENABLE_WPE_QT_API
#define ENABLE_WPE_QT_API 0
#endif
#ifndef ENABLE_X11_TARGET
#define ENABLE_X11_TARGET 0
#endif
#ifndef ENABLE_XSLT
#define ENABLE_XSLT 1
#endif

// ==================== Values ====================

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

// ==================== Helpers ====================

// Exports a function when the library is built with -fvisibility=hidden
#ifndef MIDDLEWARE_EXPORT
#if COMPILER(MSVC)
#define MIDDLEWARE_EXPORT __declspec(dllexport)
#else
#define MIDDLEWARE_EXPORT __attribute__((visibility("default")))
#endif
#endif

#ifndef LIKELY
#if COMPILER(GCC_COMPATIBLE)
#define LIKELY(x) __builtin_expect(!!(x), 1)
#else
#define LIKELY(x) (x)
#endif
#endif
#ifndef UNLIKELY
#if COMPILER(GCC_COMPATIBLE)
#define UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define UNLIKELY(x) (x)
#endif
#endif

#ifndef UNUSED_PARAM
#define UNUSED_PARAM(variable) (void)(variable)
#endif

// Active in debug builds only (NDEBUG not defined)
#ifndef ASSERT
#define ASSERT(condition) assert(condition)
#endif

#endif
