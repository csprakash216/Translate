/*
 * Copyright (C) 2006-2019 Apple, Inc. All rights reserved.
 * Copyright (C) 2009, 2010, 2011 Appcelerator, Inc. All rights reserved.
 * Copyright (C) 2011 Brent Fulgham. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE. 
 */

// BrowserWebView.cpp - single process WebView.
// Create, paint, key and close order follow Source/WebKitLegacy/win/WebView.cpp,
// so the copyright notice above must stay in this file.

#include "config.h"
#include "BrowserWebView.h"

#include "BrowserJsBridge.h"
#include "BrowserPortClients.h"

#include <JavaScriptCore/APICast.h>
#include <JavaScriptCore/InitializeThreading.h>
#include <WebCore/Color.h>
#include <WebCore/DOMWrapperWorld.h>
#include <WebCore/Document.h>
#include <WebCore/EventHandler.h>
#include <WebCore/FocusController.h>
#include <WebCore/Frame.h>
#include <WebCore/FrameLoadRequest.h>
#include <WebCore/FrameLoader.h>
#include <WebCore/FrameView.h>
#include <WebCore/GraphicsContextCairo.h>
#include <WebCore/JSDOMWindow.h>
#include <WebCore/MemoryRelease.h>
#include <WebCore/Page.h>
#include <WebCore/PlatformKeyboardEvent.h>
#include <WebCore/ResourceRequest.h>
#include <WebCore/ScriptController.h>
#include <WebCore/SecurityOrigin.h>
#include <WebCore/Settings.h>
#include <atomic>
#include <cairo.h>
#include <wtf/MainThread.h>
#include <wtf/MemoryPressureHandler.h>
#include <wtf/WallTime.h>

using namespace WebCore;

static unsigned busyDepth; // browser thread only
static std::atomic<bool> webKitStarted { false };

BrowserBusyScope::BrowserBusyScope() { ++busyDepth; }
BrowserBusyScope::~BrowserBusyScope() { --busyDepth; }

static void startWebKitOnce()
{
    if (webKitStarted)
        return;

    JSC::initialize();
    WTF::initializeMainThread(); // the calling thread becomes the browser thread
    browserPortInitialize();

    auto& memoryPressureHandler = MemoryPressureHandler::singleton();
    memoryPressureHandler.setLowMemoryHandler([](Critical critical, Synchronous synchronous) {
        WebCore::releaseMemory(critical, synchronous);
    });
    memoryPressureHandler.install();

    webKitStarted = true;
}

// ---------- Create and close ----------

BrowserWebView* BrowserWebView::create(const BrowserConfig& config, BrowserHandle handle)
{
    startWebKitOnce();

    auto* view = new BrowserWebView(config, handle);
    if (!view->initialize(config)) {
        delete view;
        return nullptr;
    }
    return view;
}

BrowserWebView::BrowserWebView(const BrowserConfig& config, BrowserHandle handle)
    : m_callbacks(config.callbacks)
    , m_handle(handle)
    , m_userAgent(config.userAgent ? config.userAgent : "")
    , m_width(config.width)
    , m_height(config.height)
    , m_transparent(config.transparent)
{
    for (size_t i = 0; i < config.allowedOriginCount; ++i) {
        if (config.allowedOrigins[i])
            m_allowedOrigins.push_back(config.allowedOrigins[i]);
    }
}

bool BrowserWebView::initialize(const BrowserConfig& config)
{
    BrowserBusyScope busy;

    m_page = browserPortCreatePage(*this, config.storagePath);
    if (!m_page) {
        BROWSER_LOG_ERROR("page not created");
        return false;
    }

    auto& settings = m_page->settings();
    settings.setScriptEnabled(config.enableJavaScript);
    settings.setLocalStorageEnabled(config.enableLocalStorage);
    settings.setLoadsImagesAutomatically(true);
    // render() paints in software with Cairo. A GL compositor needs its own paint path.
    settings.setAcceleratedCompositingEnabled(false);

    m_page->mainFrame().init(); // calls createFrameView() through your FrameLoaderClient
    if (!m_page->mainFrame().view()) {
        BROWSER_LOG_ERROR("no FrameView, check transitionToCommittedForNewPage");
        return false;
    }

    m_page->focusController().setActive(true);
    m_page->focusController().setFocused(true);
    m_page->setIsVisible(true);

    m_active = true;
    invalidate(0, 0, m_width, m_height);
    return true;
}

BrowserWebView::~BrowserWebView()
{
    BrowserBusyScope busy;

    // Stop the callbacks first, then detach the frame, then delete the page. Keep this order.
    m_active = false;
    m_bridgeAttached = false;
    if (m_page) {
        m_page->mainFrame().loader().detachFromParent();
        delete m_page;
        m_page = nullptr;
    }
    if (m_surface)
        cairo_surface_destroy(m_surface);
}

// ---------- Threads ----------

bool BrowserWebView::isBrowserThread()
{
    return !webKitStarted || isMainThread();
}

bool BrowserWebView::isBusy()
{
    return busyDepth;
}

void BrowserWebView::scheduleCommands()
{
    callOnMainThread([] {
        browserProcessCommands();
    });
}

// ---------- Middleware -> browser ----------

int BrowserWebView::loadUrl(const char* text)
{
    BrowserBusyScope busy;
    URL url { URL { }, String::fromUTF8(text) };
    if (!url.isValid() || url.protocolIsJavaScript())
        return BROWSER_INVALID_PARAM;

    auto& frame = m_page->mainFrame();
    frame.loader().load(FrameLoadRequest(frame, ResourceRequest(url)));
    return BROWSER_OK;
}

int BrowserWebView::setSetting(BrowserSetting setting, int value)
{
    BrowserBusyScope busy;
    auto& settings = m_page->settings();
    switch (setting) {
    case BROWSER_SETTING_JAVASCRIPT:
        settings.setScriptEnabled(value);
        return BROWSER_OK;
    case BROWSER_SETTING_IMAGES:
        settings.setLoadsImagesAutomatically(value);
        return BROWSER_OK;
    case BROWSER_SETTING_LOCAL_STORAGE:
        settings.setLocalStorageEnabled(value);
        return BROWSER_OK;
    case BROWSER_SETTING_FONT_SIZE:
        settings.setDefaultFontSize(value);
        return BROWSER_OK;
    }
    return BROWSER_INVALID_PARAM;
}

int BrowserWebView::resize(int width, int height)
{
    BrowserBusyScope busy;
    m_width = width;
    m_height = height;
    if (m_surface) {
        cairo_surface_destroy(m_surface);
        m_surface = nullptr;
    }
    if (auto* view = m_page->mainFrame().view())
        view->resize(width, height);

    m_dirtyLeft = m_dirtyTop = m_dirtyRight = m_dirtyBottom = 0;
    invalidate(0, 0, width, height);
    return BROWSER_OK;
}

int BrowserWebView::setVisible(bool visible)
{
    BrowserBusyScope busy;
    m_page->setIsVisible(visible);
    m_page->focusController().setActive(visible);
    return BROWSER_OK;
}

struct KeyName {
    int keyCode;
    const char* key;
    const char* code;
    const char* identifier; // WebCore uses it for scrolling and focus
};

static const KeyName keyNames[] = {
    { 8, "Backspace", "Backspace", "U+0008" },
    { 9, "Tab", "Tab", "U+0009" },
    { 13, "Enter", "Enter", "Enter" },
    { 27, "Escape", "Escape", "U+001B" },
    { 33, "PageUp", "PageUp", "PageUp" },
    { 34, "PageDown", "PageDown", "PageDown" },
    { 35, "End", "End", "End" },
    { 36, "Home", "Home", "Home" },
    { 37, "ArrowLeft", "ArrowLeft", "Left" },
    { 38, "ArrowUp", "ArrowUp", "Up" },
    { 39, "ArrowRight", "ArrowRight", "Right" },
    { 40, "ArrowDown", "ArrowDown", "Down" },
    { 403, "ColorF0Red", "", "" },
    { 404, "ColorF1Green", "", "" },
    { 405, "ColorF2Yellow", "", "" },
    { 406, "ColorF3Blue", "", "" },
    { 461, "GoBack", "", "" },
};

int BrowserWebView::sendKey(const BrowserKey& key)
{
    BrowserBusyScope busy;

    String text = String::fromUTF8(key.text ? key.text : "");
    if (key.keyCode == 13 && text.isEmpty())
        text = String("\r"); // links, buttons and forms react to the keypress of Enter

    String name = text.isEmpty() ? String("Unidentified") : text;
    String code = emptyString();
    String identifier = emptyString();
    for (auto& entry : keyNames) {
        if (entry.keyCode == key.keyCode) {
            name = String(entry.key);
            code = String(entry.code);
            identifier = String(entry.identifier);
        }
    }

    OptionSet<PlatformEvent::Modifier> modifiers;
    if (key.shift)
        modifiers.add(PlatformEvent::Modifier::ShiftKey);
    if (key.control)
        modifiers.add(PlatformEvent::Modifier::ControlKey);
    if (key.alt)
        modifiers.add(PlatformEvent::Modifier::AltKey);

    auto dispatch = [&](PlatformEvent::Type type, const String& eventText, int virtualKey) {
        // The focus can move between keydown and keypress, so read the frame every time.
        Ref<Frame> frame = m_page->focusController().focusedOrMainFrame();
        PlatformKeyboardEvent event(type, eventText, eventText, name, code, identifier, virtualKey, key.repeat, false, false, modifiers, WallTime::now());
        return frame->eventHandler().keyEvent(event);
    };

    bool handled = dispatch(key.pressed ? PlatformEvent::RawKeyDown : PlatformEvent::KeyUp, emptyString(), key.keyCode);
    if (key.pressed && !handled && !text.isEmpty())
        handled = dispatch(PlatformEvent::Char, text, text[0]);

    BrowserEvent event { };
    event.type = BROWSER_EVENT_KEY_RESULT;
    event.code = key.keyCode;
    event.pressed = key.pressed;
    event.handled = handled;
    deliver(event);
    return BROWSER_OK;
}

int BrowserWebView::sendEvent(const char* name, const char* payload)
{
    BrowserBusyScope busy;
    // A page that is not allowed can define its own window.middleware. It must not get events.
    if (!m_bridgeAttached)
        return BROWSER_DENIED;

    auto* globalObject = m_page->mainFrame().script().globalObject(mainThreadNormalWorld());
    return browserSendJsMessage(toGlobalRef(globalObject), name, payload);
}

// ---------- Painting ----------

int BrowserWebView::render()
{
    BrowserBusyScope busy;
    m_rendering = true;
    m_renderRequested = false;
    m_page->isolatedUpdateRendering(); // animations, style and layout, can change more areas

    int result = BROWSER_OK;
    if (!m_surface) {
        m_surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, m_width, m_height);
        if (cairo_surface_status(m_surface) != CAIRO_STATUS_SUCCESS) {
            cairo_surface_destroy(m_surface);
            m_surface = nullptr;
            result = BROWSER_FAILED;
            BROWSER_LOG_ERROR("no memory for a %dx%d surface", m_width, m_height);
        }
    }

    if (m_surface && m_dirtyLeft < m_dirtyRight) {
        IntRect dirty(m_dirtyLeft, m_dirtyTop, m_dirtyRight - m_dirtyLeft, m_dirtyBottom - m_dirtyTop);
        // Reset before painting, so a change made while painting is kept for the next frame.
        m_dirtyLeft = m_dirtyTop = m_dirtyRight = m_dirtyBottom = 0;
        {
            GraphicsContextCairo context(m_surface);
            context.save();
            context.clip(FloatRect(dirty));
            if (m_transparent)
                context.clearRect(FloatRect(dirty));
            else
                context.fillRect(FloatRect(dirty), Color::white);

            RefPtr<FrameView> view = m_page->mainFrame().view();
            if (view && m_page->mainFrame().contentRenderer())
                view->paint(context, dirty);
            context.restore();
        }
        cairo_surface_flush(m_surface);

        if (m_active && m_callbacks.onPresent) {
            BrowserFrame frame { };
            frame.pixels = cairo_image_surface_get_data(m_surface);
            frame.stride = cairo_image_surface_get_stride(m_surface);
            frame.width = m_width;
            frame.height = m_height;
            frame.dirtyX = dirty.x();
            frame.dirtyY = dirty.y();
            frame.dirtyWidth = dirty.width();
            frame.dirtyHeight = dirty.height();
            m_callbacks.onPresent(m_callbacks.context, &frame);
        }
    }

    m_rendering = false;
    if (result == BROWSER_OK && (m_renderRequested || m_dirtyLeft < m_dirtyRight)) {
        m_renderRequested = false;
        requestRender();
    }
    return result;
}

// Asks the middleware only once until the next render().
void BrowserWebView::requestRender()
{
    if (m_renderRequested || !m_active)
        return;
    m_renderRequested = true;
    if (!m_rendering && m_callbacks.onRenderNeeded) {
        BrowserBusyScope busy;
        m_callbacks.onRenderNeeded(m_callbacks.context);
    }
}

// ---------- WebCore / JSC -> middleware ----------

void BrowserWebView::invalidate(int x, int y, int width, int height)
{
    IntRect area(x, y, width, height);
    area.intersect(IntRect(0, 0, m_width, m_height));
    if (area.isEmpty())
        return;
    if (m_dirtyLeft < m_dirtyRight)
        area.unite(IntRect(m_dirtyLeft, m_dirtyTop, m_dirtyRight - m_dirtyLeft, m_dirtyBottom - m_dirtyTop));
    m_dirtyLeft = area.x();
    m_dirtyTop = area.y();
    m_dirtyRight = area.maxX();
    m_dirtyBottom = area.maxY();
    requestRender();
}

void BrowserWebView::renderingUpdateNeeded()
{
    requestRender();
}

void BrowserWebView::notifyEvent(BrowserEventType type, int code, const char* text)
{
    BrowserEvent event { };
    event.type = type;
    event.code = code;
    event.text = text;
    deliver(event);
}

void BrowserWebView::notifyVideoWindow(int x, int y, int width, int height)
{
    BrowserEvent event { };
    event.type = BROWSER_EVENT_VIDEO_WINDOW;
    event.x = x;
    event.y = y;
    event.width = width;
    event.height = height;
    deliver(event);
}

void BrowserWebView::deliver(const BrowserEvent& event)
{
    if (!m_active || !m_callbacks.onEvent)
        return;
    BrowserBusyScope busy;
    m_callbacks.onEvent(m_callbacks.context, &event);
}

int BrowserWebView::handleJsRequest(const char* method, const char* payload, char* response, size_t responseSize)
{
    if (!m_active || !m_bridgeAttached || !m_callbacks.onJsRequest)
        return BROWSER_DENIED;
    BrowserBusyScope busy;
    return m_callbacks.onJsRequest(m_callbacks.context, method, payload, response, responseSize);
}

void BrowserWebView::createFrameView(Frame& mainFrame)
{
    std::optional<Color> background;
    if (m_transparent)
        background = Color(Color::transparentBlack);
    mainFrame.createView(IntSize(m_width, m_height), background, { }, { });
}

// Security border between web content and the middleware: main frame and allowed origins only.
void BrowserWebView::didClearWindowObject(Frame& frame)
{
    if (!frame.isMainFrame())
        return;

    m_bridgeAttached = false; // the page before may have been an allowed one
    if (!m_callbacks.onJsRequest || !isAllowedOrigin(frame))
        return;

    auto* globalObject = frame.script().globalObject(mainThreadNormalWorld());
    m_bridgeAttached = browserAttachJsBridge(toGlobalRef(globalObject), m_handle);
}

bool BrowserWebView::isAllowedOrigin(Frame& frame) const
{
    auto* document = frame.document();
    if (!document || document->securityOrigin().isUnique())
        return false;

    auto origin = document->securityOrigin().toString().utf8();
    for (auto& allowed : m_allowedOrigins) {
        if (allowed == origin.data())
            return true;
    }
    return false;
}
