//
// Implements the macOS window backend.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <algorithm>
#include <typeinfo>
#include <native.h>
#include <native/wnd.h>
#include <bindings.h>
#include <AppKit/AppKit.h>
#include <QuartzCore/QuartzCore.h>
#include <objc/runtime.h>

#include "gpx_wnd.h"
#include "control_border.h"
#include "globals.h"
#include "../../mouse_state.h"

namespace
{
    char cursor_area_key;
    char cursor_target_key;

    // AppKit containers allocate page/pane bounds. Do not replace those
    // with the shared fallback's approximation of native edge metrics.
    NSRect content_frame(native::wnd &owner, NSView *view, NSRect proposed) {
        auto *parent = owner.get_parent();
        if ([view superview] &&
            (dynamic_cast<native::tab_view *>(parent) ||
             dynamic_cast<native::split_view *>(parent))) {
            const NSSize size = [[view superview] bounds].size;
            const native::size actual(
                static_cast<native::dim>(std::clamp<CGFloat>(size.width, 0, 65535)),
                static_cast<native::dim>(std::clamp<CGFloat>(size.height, 0, 65535)));
            if (owner.get_position().x || owner.get_position().y)
                owner.on_native_move(native::point(0, 0));
            if (owner.get_dimensions().w != actual.w ||
                owner.get_dimensions().h != actual.h)
                owner.on_native_resize(actual);
            return NSMakeRect(0, 0, actual.w, actual.h);
        }
        if (dynamic_cast<native::combo_box *>(&owner))
            return [view frameForAlignmentRect:proposed];
        return proposed;
    }

    NSCursor *cursor_for(native::mouse_cursor cursor) {
        if (cursor == native::mouse_cursor::hidden) {
            static NSCursor *hidden = [[NSCursor alloc] initWithImage:
                [[[NSImage alloc] initWithSize:NSMakeSize(1, 1)] autorelease]
                hotSpot:NSZeroPoint];
            return hidden;
        }
        if (cursor == native::mouse_cursor::ibeam)
            return [NSCursor IBeamCursor];
        if (cursor == native::mouse_cursor::crosshair)
            return [NSCursor crosshairCursor];
        if (cursor == native::mouse_cursor::resize_horizontal)
            return [NSCursor resizeLeftRightCursor];
        if (cursor == native::mouse_cursor::resize_vertical)
            return [NSCursor resizeUpDownCursor];
        if (cursor == native::mouse_cursor::resize_northwest_southeast ||
            cursor == native::mouse_cursor::resize_northeast_southwest)
            return [NSCursor crosshairCursor];
        return [NSCursor arrowCursor];
    }
} // namespace

namespace mac
{
    NSRect border_clip_bounds(native::wnd &owner, NSView *view) {
        const auto sides = owner.get_border_sides();
        NSRect bounds = [view bounds];
        NSRect edges = bounds;
        if (typeid(owner) == typeid(native::button)) {
            // Rounded AppKit buttons keep an intrinsic bezel height inside
            // caller-supplied frames. The view margin is not its border.
            NSRect frame = [view frame];
            const CGFloat intrinsic = [view intrinsicContentSize].height;
            if (intrinsic > 0) {
                // Intrinsic sizes describe the alignment rectangle, not the
                // full NSView frame with its native margins.
                const CGFloat height = [view frameForAlignmentRect:
                    NSMakeRect(0, 0, frame.size.width, intrinsic)].size.height;
                frame.origin.y += (frame.size.height - height) / 2;
                frame.size.height = height;
            }
            const NSRect aligned = [view alignmentRectForFrame:frame];
            edges = NSIntersectionRect(bounds,
                [[view superview] convertRect:aligned toView:view]);
        }
        const CGFloat left = native::has_border(sides, native::border_sides::left)
            ? 0 : std::max<CGFloat>(2, NSMinX(edges) - NSMinX(bounds));
        const CGFloat right = native::has_border(sides, native::border_sides::right)
            ? 0 : std::max<CGFloat>(2, NSMaxX(bounds) - NSMaxX(edges));
        const CGFloat low = NSMinY(edges) - NSMinY(bounds);
        const CGFloat high = NSMaxY(bounds) - NSMaxY(edges);
        const CGFloat top = native::has_border(sides, native::border_sides::top)
            ? 0 : std::max<CGFloat>(2, [view isFlipped] ? low : high);
        const CGFloat bottom = native::has_border(sides, native::border_sides::bottom)
            ? 0 : std::max<CGFloat>(2, [view isFlipped] ? high : low);
        bounds.origin.x += left;
        bounds.origin.y += [view isFlipped] ? top : bottom;
        bounds.size.width = std::max<CGFloat>(0, bounds.size.width - left - right);
        bounds.size.height = std::max<CGFloat>(0, bounds.size.height - top - bottom);
        return bounds;
    }
}

@interface native_cursor_target : NSObject {
    NSCursor *_cursor;
    native::wnd *_owner;
    NSView *_view;
    std::weak_ptr<native::detail::wnd_lifetime> _lifetime;
}

- (id)initWithCursor:(NSCursor *)cursor owner:(native::wnd *)owner view:(NSView *)view;
- (void)cursorUpdate:(NSEvent *)event;
- (void)mouseEntered:(NSEvent *)event;
- (void)mouseExited:(NSEvent *)event;
- (void)mouseMoved:(NSEvent *)event;
@end

@implementation native_cursor_target

- (id)initWithCursor:(NSCursor *)cursor owner:(native::wnd *)owner view:(NSView *)view {
    self = [super init];
    if (self) {
        _cursor = [cursor retain];
        _owner = owner;
        _view = view;
        _lifetime = native::detail::mouse_access::lifetime(*owner);
    }
    return self;
}

- (void)dealloc {
    [_cursor release];
    [super dealloc];
}

- (void)cursorUpdate:(NSEvent *)event {
    auto lifetime = _lifetime.lock();
    if (!lifetime || !lifetime->alive) return;
    const NSPoint position = [_view convertPoint:[event locationInWindow] fromView:nil];
    // An ancestor's tracking area also covers its child controls. Only
    // the actual hit view may replace AppKit's child cursor.
    NSView *hit = [_view hitTest:[_view convertPoint:position
        toView:[_view superview]]];
    if (hit != _view) return;
    const native::point local(static_cast<native::coord>(position.x),
                              static_cast<native::coord>(position.y));
    const auto weak = _lifetime;
    native::detail::pointer_hover(_owner, local);
    lifetime = weak.lock();
    if (!lifetime || !lifetime->alive) return;
    [cursor_for(native::detail::pointer_cursor(*_owner, local)) set];
}

- (void)mouseEntered:(NSEvent *)event { [self cursorUpdate:event]; }
- (void)mouseMoved:(NSEvent *)event {
    // Refreshing mouse state can replace this tracking area's target.
    [self retain];
    [self cursorUpdate:event];
    auto lifetime = _lifetime.lock();
    if (lifetime && lifetime->alive &&
        dynamic_cast<native::app_wnd *>(_owner)) {
        // Window rulers track even when a native child owns the cursor.
        const NSPoint position = [_view convertPoint:[event locationInWindow]
            fromView:nil];
        _owner->on_native_mouse_move(native::point(
            static_cast<native::coord>(position.x),
            static_cast<native::coord>(position.y)));
    }
    [self release];
}
- (void)mouseExited:(NSEvent *)event {
    (void)event;
    auto lifetime = _lifetime.lock();
    if (lifetime && lifetime->alive)
        native::detail::pointer_leave(*_owner, native::point{});
}
@end

namespace native
{
    void wnd::focus_native() {
        NSView *view = mac::view_from_control(this);
        if ([view isKindOfClass:[NSScrollView class]])
            view = [(NSScrollView *)view documentView];
        if (view) [[view window] makeFirstResponder:view];
    }

    void wnd::apply_border_sides() {
        if (!(dynamic_cast<button *>(this) || dynamic_cast<text_edit *>(this) ||
              dynamic_cast<combo_box *>(this) || dynamic_cast<list *>(this) ||
              dynamic_cast<tree_view *>(this) || dynamic_cast<table_view *>(this) ||
              dynamic_cast<tab_view *>(this) || dynamic_cast<icon_view *>(this) ||
              dynamic_cast<accordion *>(this))) return;
        NSView *view = mac::view_from_control(this);
        if (!view) return;
        const auto sides = get_border_sides();
        if (typeid(*this) == typeid(button)) {
            // Removing a rounded bezel by clipping its straight edges leaves
            // four curved fragments. Let AppKit omit the complete bezel.
            [(NSButton *)view setBordered:sides != border_sides::none];
            if (sides == border_sides::none) {
                [[view layer] setMask:nil];
                [view setNeedsDisplay:YES];
                return;
            }
        }
        // Borderless read-only text serves as native selectable static text.
        // Neither its scroll host nor its editor should add a white rectangle.
        if (auto *editor = dynamic_cast<text_edit *>(this)) {
            auto *binding = mac::text_edit_bindings.object_from_handle(editor);
            const bool label = editor->get_read_only() && sides == border_sides::none;
            if (binding && binding->field) {
                [binding->field setBezeled:sides != border_sides::none];
                [binding->field setDrawsBackground:!label];
                [binding->field setTextColor:label ? [NSColor labelColor] : [NSColor controlTextColor]];
            } else if (binding && binding->text_view) {
                [binding->scroll setBorderType:sides == border_sides::none ? NSNoBorder : NSBezelBorder];
                [binding->scroll setDrawsBackground:!label];
                [binding->scroll setHasVerticalScroller:!label];
                [binding->text_view setDrawsBackground:!label];
                [binding->text_view setTextColor:label ? [NSColor labelColor] : [NSColor textColor]];
                if (label) [binding->text_view setFont:[NSFont systemFontOfSize:[NSFont systemFontSize]]];
            }
        }
        if (sides == border_sides::all) {
            [[view layer] setMask:nil];
            return;
        }
        [view setWantsLayer:YES];
        const NSRect bounds = mac::border_clip_bounds(*this, view);
        CAShapeLayer *mask = [CAShapeLayer layer];
        CGPathRef path = CGPathCreateWithRect(NSRectToCGRect(bounds), nullptr);
        [mask setPath:path];
        CGPathRelease(path);
        [[view layer] setMask:mask];
        [view setNeedsDisplay:YES];
    }

    void wnd::apply_position() {
        if (NSView *control = mac::view_from_control(this)) {
            NSRect frame = [control frame];
            frame.origin = NSMakePoint(_bounds.p.x, _bounds.p.y);
            if (dynamic_cast<combo_box *>(this)) frame.size = NSMakeSize(_bounds.w(), _bounds.h());
            [control setFrame:content_frame(*this, control, frame)];
            return;
        }

        NSWindow *window = mac::wnd_bindings.handle_from_object(this);
        if (window) {
            [window
                setFrameOrigin:NSMakePoint(_bounds.p.x, _bounds.p.y)];
        }
    }

    void wnd::apply_dimensions() {
        if (NSView *control = mac::view_from_control(this)) {
            NSRect frame = [control frame];
            frame.size = NSMakeSize(_bounds.d.w, _bounds.d.h);
            if (dynamic_cast<combo_box *>(this)) frame.origin = NSMakePoint(_bounds.x1(), _bounds.y1());
            [control setFrame:content_frame(*this, control, frame)];
            return;
        }

        NSWindow *window = mac::wnd_bindings.handle_from_object(this);
        if (window) {
            [window
                setContentSize:NSMakeSize(_bounds.d.w, _bounds.d.h)];
        }
    }

    void wnd::apply_bounds() {
        NSRect frame = NSMakeRect(
            _bounds.p.x, _bounds.p.y, _bounds.d.w, _bounds.d.h);

        if (NSView *control = mac::view_from_control(this)) {
            [control setFrame:content_frame(*this, control, frame)];
            return;
        }

        NSWindow *window = mac::wnd_bindings.handle_from_object(this);
        if (window)
            [window setFrame:frame display:YES];
    }

    void wnd::apply_parent() {
        if (NSView *control = mac::view_from_control(this)) {
            [control removeFromSuperview];
            if (NSView *parent = mac::parent_view(_parent, this))
                [parent addSubview:control];
            return;
        }

        NSWindow *child = mac::wnd_bindings.handle_from_object(this);
        if (!child)
            return;

        if ([child parentWindow])
            [[child parentWindow] removeChildWindow:child];

        NSWindow *parent =
            _parent ? mac::wnd_bindings.handle_from_object(_parent)
                    : nil;
        if (parent)
            [parent addChildWindow:child ordered:NSWindowAbove];
    }

    void wnd::apply_cursor() {
        NSView *view = mac::view_from_control(this);
        if (!view) {
            NSWindow *window =
                mac::wnd_bindings.handle_from_object(this);
            view = window ? [window contentView] : nil;
        }
        if (!view)
            return;

        NSTrackingArea *old_area = objc_getAssociatedObject(
            view, &cursor_area_key);
        if (old_area)
            [view removeTrackingArea:old_area];

        NSPoint position = [view convertPoint:
            [[view window] mouseLocationOutsideOfEventStream] fromView:nil];
        NSCursor *cursor = cursor_for(detail::pointer_cursor(*this, point(
            static_cast<coord>(position.x), static_cast<coord>(position.y))));
        native_cursor_target *target =
            [[native_cursor_target alloc] initWithCursor:cursor owner:this view:view];
        NSTrackingArea *area = [[NSTrackingArea alloc]
            initWithRect:NSZeroRect
                 options:NSTrackingCursorUpdate | NSTrackingMouseEnteredAndExited |
                         NSTrackingMouseMoved |
                         NSTrackingInVisibleRect |
                         NSTrackingActiveInKeyWindow
                   owner:target
                userInfo:nil];
        [view addTrackingArea:area];
        objc_setAssociatedObject(view,
                                 &cursor_target_key,
                                 target,
                                 OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        objc_setAssociatedObject(view,
                                 &cursor_area_key,
                                 area,
                                 OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        [target release];
        [area release];

        NSWindow *window = [view window];
        if (window) {
            NSPoint point = [view convertPoint:
                [window mouseLocationOutsideOfEventStream]
                                      fromView:nil];
            if ([window isKeyWindow] && [view hitTest:[view convertPoint:point
                    toView:[view superview]]] == view &&
                NSMouseInRect(point, [view bounds], [view isFlipped]))
                [cursor set];
        }
    }

    wnd &wnd::invalidate_native() {
        if (!_created)
            return *this;

        if (NSView *control =
                mac::view_from_control(this)) {
            [control setNeedsDisplay:YES];
            return *this;
        }

        NSWindow *nswin = mac::wnd_bindings.handle_from_object(
            this);
        if (nswin) {
            [[nswin contentView] setNeedsDisplay:YES];
        }

        return *this;
    }

    wnd &wnd::invalidate_native(const rect &r) {
        if (!_created)
            return *this;

        if (NSView *control =
                mac::view_from_control(this)) {
            [control
                setNeedsDisplayInRect:NSMakeRect(
                                          r.p.x, r.p.y, r.d.w, r.d.h)];
            return *this;
        }

        NSWindow *nswin = mac::wnd_bindings.handle_from_object(
            this);
        if (nswin) {
            NSRect rect = NSMakeRect(r.p.x, r.p.y, r.d.w, r.d.h);
            [[nswin contentView] setNeedsDisplayInRect:rect];
        }

        return *this;
    }

    gpx &wnd::get_gpx() {
        if (!_created)
            throw std::runtime_error(
                "Cannot obtain gpx before window is created.");

        if (!_gpx)
            _gpx = new gpx_wnd(this);

        return *_gpx;
    }

} // namespace native

namespace native::detail
{
    mouse_capabilities backend_mouse_capabilities() { return {true, true, false, false}; }
    bool backend_capture_mouse(wnd &owner, mouse_capture_options, std::string &error) {
        // AppKit delivers a held drag to the view that received the press,
        // also outside its window; no further native grab is required.
        if (!pointer_buttons_held(owner) || [NSEvent pressedMouseButtons] == 0) {
            error = "AppKit drag capture requires a held mouse button.";
            return false;
        }
        return true;
    }
    void backend_release_mouse(wnd &owner, mouse_capture_mode) { backend_refresh_mouse(owner); }
    void backend_refresh_mouse(wnd &owner) { mouse_access::refresh(owner); }
}
