// Mac Cocoa window backend, first step (eighty-ninth
// cut B group, 2026-12-26): real NSWindow +
// CAMetalLayer creation and event pump feeding the
// platform-independent data layer in
// include/weftforge/editor/editor_cocoa_window89.h
// (config model, keycode/modifier/mouse/wheel/
// resize/focus/backing-scale mapping, named close
// state machine, IEditorWindow adapter).
//
// CMake registers this translation unit only on
// APPLE (with -fobjc-arc, linking Cocoa, QuartzCore
// and Metal frameworks); it is never compiled on
// other platforms. The preparation VM has no
// Mac/Xcode: compilation and every real-window
// behaviour here are NOT_VERIFIED, statically
// checked only (tools/editor-cocoa89/
// verify_cocoa89.py). Nothing in this file claims a
// window was shown, a click was received, or a
// Metal drawable was presented: cocoa_native_present
// counts the frame in the adapter and flushes the
// Core Animation transaction; acquiring a drawable
// waits for the renderer step (MoltenVK
// VK_EXT_metal_surface over this CAMetalLayer).
// Real GPU NOT_VERIFIED. A3 unauthorized, AiPolicy
// not widened. carrier 0/4, template 0/7,
// READY NONE, formal 0.

#if !defined(__APPLE__)
#error "cocoa_window.mm is APPLE-only; CMake must not register it elsewhere"
#endif

#import <Cocoa/Cocoa.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>

#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

#include "weftforge/editor/editor_cocoa_window89.h"

namespace cocoa89 = wf::editor::cocoa89;

namespace {

NSWindowStyleMask map_style_mask(std::uint32_t mask) {
  NSWindowStyleMask out = NSWindowStyleMaskBorderless;
  if ((mask & static_cast<std::uint32_t>(
                  cocoa89::CocoaStyleBit::Titled)) != 0)
    out |= NSWindowStyleMaskTitled;
  if ((mask & static_cast<std::uint32_t>(
                  cocoa89::CocoaStyleBit::Closable)) != 0)
    out |= NSWindowStyleMaskClosable;
  if ((mask & static_cast<std::uint32_t>(
                  cocoa89::CocoaStyleBit::Miniaturizable)) != 0)
    out |= NSWindowStyleMaskMiniaturizable;
  if ((mask & static_cast<std::uint32_t>(
                  cocoa89::CocoaStyleBit::Resizable)) != 0)
    out |= NSWindowStyleMaskResizable;
  if ((mask & static_cast<std::uint32_t>(
                  cocoa89::CocoaStyleBit::FullSizeContentView)) != 0)
    out |= NSWindowStyleMaskFullSizeContentView;
  return out;
}

MTLPixelFormat map_pixel_format(cocoa89::CocoaMetalPixelFormat f) {
  switch (f) {
    case cocoa89::CocoaMetalPixelFormat::Bgra8Unorm:
      return MTLPixelFormatBGRA8Unorm;
    case cocoa89::CocoaMetalPixelFormat::Bgra8UnormSrgb:
      return MTLPixelFormatBGRA8Unorm_sRGB;
  }
  return MTLPixelFormatBGRA8Unorm;
}

bool on_main_thread() { return [NSThread isMainThread] == YES; }

}  // namespace

// Content view: first responder, tracking area for
// mouseMoved, and the NSEvent -> adapter mapping.
// isFlipped stays NO (Cocoa default): view
// coordinates are origin bottom-left, y up, which
// is exactly what the data layer flip_mouse_y
// expects; the flip to engine top-left happens in
// the adapter, never here.
@interface WFCocoaContentView : NSView {
 @public
  cocoa89::CocoaEditorWindowAdapter* adapter;  // non-owning
}
@end

@implementation WFCocoaContentView

- (BOOL)acceptsFirstResponder {
  return YES;
}

- (BOOL)acceptsFirstMouse:(NSEvent*)event {
  (void)event;
  return YES;
}

- (void)updateTrackingAreas {
  [super updateTrackingAreas];
  for (NSTrackingArea* area in [self trackingAreas]) {
    [self removeTrackingArea:area];
  }
  NSTrackingAreaOptions options = NSTrackingMouseMoved |
                                  NSTrackingActiveInKeyWindow |
                                  NSTrackingInVisibleRect;
  NSTrackingArea* area =
      [[NSTrackingArea alloc] initWithRect:NSZeroRect
                                   options:options
                                     owner:self
                                  userInfo:nil];
  [self addTrackingArea:area];
}

- (NSPoint)contentPointForEvent:(NSEvent*)event {
  return [self convertPoint:[event locationInWindow] fromView:nil];
}

- (void)keyDown:(NSEvent*)event {
  if (adapter == nullptr) return;
  adapter->inject_key(static_cast<std::uint16_t>([event keyCode]),
                      true, [event isARepeat] == YES);
  // Text: Command/Control chords are shortcuts, not
  // text. Function-key characters live in the
  // NSFunctionKey private-use range and are keys,
  // not text. Control characters are refused by
  // name in the data layer.
  NSEventModifierFlags flags = [event modifierFlags];
  if ((flags & (NSEventModifierFlagCommand |
                NSEventModifierFlagControl)) != 0) {
    return;
  }
  NSString* characters = [event characters];
  NSUInteger length = [characters length];
  for (NSUInteger i = 0; i < length; ++i) {
    unichar unit = [characters characterAtIndex:i];
    char32_t code_point = static_cast<char32_t>(unit);
    if (unit >= 0xD800 && unit <= 0xDBFF && i + 1 < length) {
      unichar low = [characters characterAtIndex:(i + 1)];
      if (low >= 0xDC00 && low <= 0xDFFF) {
        code_point = 0x10000 +
                     ((static_cast<char32_t>(unit) - 0xD800) << 10) +
                     (static_cast<char32_t>(low) - 0xDC00);
        ++i;
      }
    }
    if (code_point >= 0xF700 && code_point <= 0xF8FF) continue;
    adapter->inject_text(code_point);
  }
}

- (void)keyUp:(NSEvent*)event {
  if (adapter == nullptr) return;
  adapter->inject_key(static_cast<std::uint16_t>([event keyCode]),
                      false, false);
}

- (void)flagsChanged:(NSEvent*)event {
  if (adapter == nullptr) return;
  adapter->inject_modifiers(
      static_cast<std::uint64_t>([event modifierFlags]));
}

- (void)mouseMoved:(NSEvent*)event {
  if (adapter == nullptr) return;
  NSPoint p = [self contentPointForEvent:event];
  adapter->inject_mouse_move(static_cast<float>(p.x),
                             static_cast<float>(p.y));
}

- (void)mouseDragged:(NSEvent*)event {
  [self mouseMoved:event];
}

- (void)rightMouseDragged:(NSEvent*)event {
  [self mouseMoved:event];
}

- (void)otherMouseDragged:(NSEvent*)event {
  [self mouseMoved:event];
}

- (void)handleButton:(NSEvent*)event
             pressed:(BOOL)pressed
        buttonNumber:(NSInteger)buttonNumber {
  if (adapter == nullptr) return;
  NSPoint p = [self contentPointForEvent:event];
  // Extra buttons are refused by name in the data
  // layer (CocoaMouseButtonUnsupported).
  adapter->inject_mouse_button(
      static_cast<std::int64_t>(buttonNumber), pressed == YES,
      static_cast<float>(p.x), static_cast<float>(p.y));
}

- (void)mouseDown:(NSEvent*)event {
  [self handleButton:event pressed:YES buttonNumber:0];
}

- (void)mouseUp:(NSEvent*)event {
  [self handleButton:event pressed:NO buttonNumber:0];
}

- (void)rightMouseDown:(NSEvent*)event {
  [self handleButton:event pressed:YES buttonNumber:1];
}

- (void)rightMouseUp:(NSEvent*)event {
  [self handleButton:event pressed:NO buttonNumber:1];
}

- (void)otherMouseDown:(NSEvent*)event {
  [self handleButton:event
             pressed:YES
        buttonNumber:[event buttonNumber]];
}

- (void)otherMouseUp:(NSEvent*)event {
  [self handleButton:event
             pressed:NO
        buttonNumber:[event buttonNumber]];
}

- (void)scrollWheel:(NSEvent*)event {
  if (adapter == nullptr) return;
  NSPoint p = [self contentPointForEvent:event];
  adapter->inject_wheel(
      static_cast<float>([event scrollingDeltaY]),
      [event hasPreciseScrollingDeltas] == YES,
      static_cast<float>(p.x), static_cast<float>(p.y));
}

@end

// Window delegate: resize / backing-scale / focus /
// miniaturize notifications and the close request.
// windowShouldClose: always answers NO (the data
// layer records CloseRequested and the application
// decides, Win32 WM_CLOSE parity); the application
// confirms through the adapter and then calls
// cocoa_native_destroy.
@interface WFCocoaWindowDelegate : NSObject <NSWindowDelegate> {
 @public
  cocoa89::CocoaEditorWindowAdapter* adapter;  // non-owning
  __weak NSWindow* window;
  __weak CAMetalLayer* metalLayer;
}
- (void)syncGeometry;
@end

@implementation WFCocoaWindowDelegate

- (void)syncGeometry {
  if (adapter == nullptr || window == nil) return;
  NSSize content = [[window contentView] bounds].size;
  CGFloat scale = [window backingScaleFactor];
  adapter->inject_resize(static_cast<double>(content.width),
                         static_cast<double>(content.height),
                         static_cast<float>(scale));
  if (metalLayer != nil) {
    metalLayer.contentsScale = scale;
    metalLayer.drawableSize =
        CGSizeMake(static_cast<CGFloat>(adapter->backing_width_px()),
                   static_cast<CGFloat>(adapter->backing_height_px()));
  }
}

- (BOOL)windowShouldClose:(NSWindow*)sender {
  (void)sender;
  if (adapter != nullptr) {
    // A repeated request is refused by name in the
    // data layer; either way AppKit must not close
    // the window behind the application's back.
    adapter->inject_close_request();
  }
  return NO;
}

- (void)windowDidResize:(NSNotification*)notification {
  (void)notification;
  [self syncGeometry];
}

- (void)windowDidChangeBackingProperties:(NSNotification*)notification {
  (void)notification;
  [self syncGeometry];
}

- (void)windowDidBecomeKey:(NSNotification*)notification {
  (void)notification;
  if (adapter != nullptr) adapter->inject_focus(true);
}

- (void)windowDidResignKey:(NSNotification*)notification {
  (void)notification;
  if (adapter != nullptr) adapter->inject_focus(false);
}

- (void)windowDidMiniaturize:(NSNotification*)notification {
  (void)notification;
  if (adapter != nullptr) adapter->inject_minimized(true);
}

- (void)windowDidDeminiaturize:(NSNotification*)notification {
  (void)notification;
  if (adapter != nullptr) adapter->inject_minimized(false);
}

@end

namespace {

struct CocoaNativeState {
  __strong NSWindow* window = nil;
  __strong WFCocoaContentView* view = nil;
  __strong WFCocoaWindowDelegate* delegate = nil;
  __strong CAMetalLayer* layer = nil;
  __strong id<MTLDevice> device = nil;
};

std::unordered_map<cocoa89::CocoaEditorWindowAdapter*,
                   std::unique_ptr<CocoaNativeState>>&
native_states() {
  static std::unordered_map<cocoa89::CocoaEditorWindowAdapter*,
                            std::unique_ptr<CocoaNativeState>>
      states;
  return states;
}

CocoaNativeState* find_state(cocoa89::CocoaEditorWindowAdapter& a) {
  auto it = native_states().find(&a);
  return it == native_states().end() ? nullptr : it->second.get();
}

}  // namespace

namespace wf::editor::cocoa89 {

std::string cocoa_native_create(CocoaEditorWindowAdapter& adapter,
                                const CocoaWindowConfig& cfg) {
  if (!on_main_thread()) return "CocoaNotMainThread";
  if (find_state(adapter) != nullptr)
    return "CocoaNativeAlreadyAttached";
  std::string err = adapter.open_with_config(cfg);
  if (!err.empty()) return err;

  NSApplication* app = [NSApplication sharedApplication];
  [app setActivationPolicy:NSApplicationActivationPolicyRegular];
  [app finishLaunching];

  NSString* title =
      [NSString stringWithUTF8String:cfg.title.c_str()];
  if (title == nil) {
    adapter.close();
    return "CocoaTitleInvalidUtf8";
  }

  id<MTLDevice> device = MTLCreateSystemDefaultDevice();
  if (device == nil) {
    adapter.close();
    return "CocoaMetalDeviceUnavailable";
  }

  NSRect content_rect = NSMakeRect(
      0.0, 0.0,
      static_cast<CGFloat>(cfg.content_width_points),
      static_cast<CGFloat>(cfg.content_height_points));
  NSWindow* window = [[NSWindow alloc]
      initWithContentRect:content_rect
                styleMask:map_style_mask(cfg.style_mask)
                  backing:NSBackingStoreBuffered
                    defer:NO];
  if (window == nil) {
    adapter.close();
    return "CocoaWindowCreationFailed";
  }
  [window setTitle:title];
  [window setReleasedWhenClosed:NO];
  [window setContentMinSize:NSMakeSize(
      static_cast<CGFloat>(cfg.min_width_points),
      static_cast<CGFloat>(cfg.min_height_points))];
  [window center];

  WFCocoaContentView* view =
      [[WFCocoaContentView alloc] initWithFrame:content_rect];
  view->adapter = &adapter;

  CAMetalLayer* layer = [CAMetalLayer layer];
  layer.device = device;
  layer.pixelFormat = map_pixel_format(cfg.metal.pixel_format);
  layer.framebufferOnly = cfg.metal.framebuffer_only ? YES : NO;
  layer.presentsWithTransaction =
      cfg.metal.presents_with_transaction ? YES : NO;
  layer.maximumDrawableCount =
      static_cast<NSUInteger>(cfg.metal.maximum_drawable_count);
  layer.contentsScale = [window backingScaleFactor];
  layer.drawableSize = CGSizeMake(
      static_cast<CGFloat>(adapter.backing_width_px()),
      static_cast<CGFloat>(adapter.backing_height_px()));
  [view setWantsLayer:YES];
  [view setLayer:layer];
  [window setContentView:view];

  WFCocoaWindowDelegate* delegate =
      [[WFCocoaWindowDelegate alloc] init];
  delegate->adapter = &adapter;
  delegate->window = window;
  delegate->metalLayer = layer;
  [window setDelegate:delegate];

  CocoaNativeHandles handles;
  handles.ns_window = (__bridge void*)window;
  handles.content_view = (__bridge void*)view;
  handles.metal_layer = (__bridge void*)layer;
  err = adapter.mark_native_attached(handles);
  if (!err.empty()) {
    view->adapter = nullptr;
    delegate->adapter = nullptr;
    [window setDelegate:nil];
    [window close];
    adapter.close();
    return err;
  }

  auto state = std::make_unique<CocoaNativeState>();
  state->window = window;
  state->view = view;
  state->delegate = delegate;
  state->layer = layer;
  state->device = device;
  native_states().emplace(&adapter, std::move(state));

  if (cfg.initially_visible) {
    [window makeKeyAndOrderFront:nil];
    [window makeFirstResponder:view];
    // Never report init success for an invisible
    // window (Win32 backend parity).
    if ([window isVisible] != YES ||
        [window isMiniaturized] == YES) {
      cocoa_native_destroy(adapter);
      return "CocoaWindowNotVisibleAfterShow";
    }
    NSSize content = [[window contentView] bounds].size;
    if (std::round(static_cast<double>(content.width)) !=
            static_cast<double>(cfg.content_width_points) ||
        std::round(static_cast<double>(content.height)) !=
            static_cast<double>(cfg.content_height_points)) {
      cocoa_native_destroy(adapter);
      return "CocoaContentSizeMismatch";
    }
  }
  // Sync the real backing scale (the config value
  // was only the creation guess): a difference
  // queues DpiChanged through the data layer and
  // resizes the drawable to backing pixels.
  [delegate syncGeometry];
  return "";
}

std::string cocoa_native_pump_events(
    CocoaEditorWindowAdapter& adapter) {
  if (!on_main_thread()) return "CocoaNotMainThread";
  if (find_state(adapter) == nullptr)
    return "CocoaNativeNotAttached";
  NSApplication* app = [NSApplication sharedApplication];
  // Bounded drain: a flooded event queue must not
  // starve the frame loop; leftovers pump next call.
  for (int i = 0; i < 512; ++i) {
    NSEvent* event =
        [app nextEventMatchingMask:NSEventMaskAny
                         untilDate:[NSDate distantPast]
                            inMode:NSDefaultRunLoopMode
                           dequeue:YES];
    if (event == nil) break;
    [app sendEvent:event];
  }
  [app updateWindows];
  return "";
}

std::string cocoa_native_present(CocoaEditorWindowAdapter& adapter) {
  if (!on_main_thread()) return "CocoaNotMainThread";
  if (find_state(adapter) == nullptr)
    return "CocoaNativeNotAttached";
  // No drawable is acquired in this step (renderer
  // wiring is later); refuse by name when the data
  // layer refuses the frame instead of pretending
  // a present happened.
  if (!adapter.present()) return "CocoaPresentRefused";
  [CATransaction flush];
  return "";
}

std::string cocoa_native_destroy(CocoaEditorWindowAdapter& adapter) {
  if (!on_main_thread()) return "CocoaNotMainThread";
  auto it = native_states().find(&adapter);
  if (it == native_states().end())
    return "CocoaNativeNotAttached";
  CocoaNativeState* state = it->second.get();
  if (state->view != nil) state->view->adapter = nullptr;
  if (state->delegate != nil) state->delegate->adapter = nullptr;
  if (state->window != nil) {
    [state->window setDelegate:nil];
    [state->window orderOut:nil];
    [state->window close];
  }
  native_states().erase(it);
  adapter.mark_native_detached();
  adapter.close();
  return "";
}

}  // namespace wf::editor::cocoa89
