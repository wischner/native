//
// Resolves standard command artwork from AppKit's SF Symbols catalog,
// tinted with the label colour of the application's current appearance.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include <native/graphics.h>
#include <native/standard_icon.h>

#import <AppKit/AppKit.h>

#include <algorithm>
#include <cstdint>

namespace
{
    constexpr int icon_size = 24;

    // Return the SF Symbol AppKit applications use for one command.
    NSString *symbol_name(native::standard_icon_id id) {
        using native::standard_icon_id;
        switch (id) {
        case standard_icon_id::file_new: return @"doc.badge.plus";
        case standard_icon_id::file_open: return @"folder";
        case standard_icon_id::file_save: return @"square.and.arrow.down";
        case standard_icon_id::file_save_as: return @"square.and.arrow.down.on.square";
        case standard_icon_id::file_close: return @"xmark";
        case standard_icon_id::cut: return @"scissors";
        case standard_icon_id::copy: return @"doc.on.doc";
        case standard_icon_id::paste: return @"doc.on.clipboard";
        case standard_icon_id::undo: return @"arrow.uturn.backward";
        case standard_icon_id::redo: return @"arrow.uturn.forward";
        case standard_icon_id::print: return @"printer";
        case standard_icon_id::find: return @"magnifyingglass";
        }
        return nil;
    }
} // namespace

namespace native
{
    // Symbols follow the appearance active when requested, so each call
    // rasterizes fresh artwork rather than caching one appearance.
    std::shared_ptr<const img> standard_icon(standard_icon_id id) {
        @autoreleasepool {
            NSString *name = symbol_name(id);
            NSImage *symbol = name
                ? [NSImage imageWithSystemSymbolName:name accessibilityDescription:nil]
                : nil;
            if (!symbol) return {};
            symbol = [symbol imageWithSymbolConfiguration:
                [NSImageSymbolConfiguration configurationWithPointSize:17
                    weight:NSFontWeightRegular scale:NSImageSymbolScaleMedium]];
            NSBitmapImageRep *bitmap = [[[NSBitmapImageRep alloc]
                initWithBitmapDataPlanes:nullptr pixelsWide:icon_size pixelsHigh:icon_size
                bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO
                colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:icon_size * 4
                bitsPerPixel:32] autorelease];
            if (!bitmap) return {};
            NSAppearance *appearance = NSApp ? [NSApp effectiveAppearance]
                                             : [NSAppearance currentDrawingAppearance];
            [NSGraphicsContext saveGraphicsState];
            [NSGraphicsContext setCurrentContext:
                [NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap]];
            [appearance performAsCurrentDrawingAppearance:^{
                const NSSize size = [symbol size];
                const CGFloat scale = std::min<CGFloat>(1, std::min(
                    icon_size / std::max<CGFloat>(1, size.width),
                    icon_size / std::max<CGFloat>(1, size.height)));
                const NSSize fitted = NSMakeSize(size.width * scale, size.height * scale);
                [symbol drawInRect:NSMakeRect((icon_size - fitted.width) / 2,
                                              (icon_size - fitted.height) / 2,
                                              fitted.width, fitted.height)];
                // Template symbols carry shape in alpha; apply label ink.
                [[NSColor labelColor] set];
                NSRectFillUsingOperation(NSMakeRect(0, 0, icon_size, icon_size),
                                         NSCompositingOperationSourceAtop);
            }];
            [NSGraphicsContext restoreGraphicsState];
            auto image = std::make_shared<img>(icon_size, icon_size);
            const std::uint8_t *data = [bitmap bitmapData];
            bool visible = false;
            for (int index = 0; index < icon_size * icon_size; ++index) {
                const unsigned alpha = data[index * 4 + 3];
                // AppKit bitmaps are premultiplied; publish straight RGBA.
                auto channel = [&](int offset) {
                    return alpha ? std::uint8_t(std::min(255U,
                        (unsigned(data[index * 4 + offset]) * 255U + alpha / 2U) / alpha))
                                 : std::uint8_t(0);
                };
                image->pixels()[index] = rgba(channel(0), channel(1), channel(2),
                                              std::uint8_t(alpha));
                visible = visible || alpha != 0;
            }
            if (!visible) return {};
            return image;
        }
    }
} // namespace native
