//
// Implements shared AppKit file-panel configuration, path conversion,
// and cancellation of an active asynchronous sheet.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include "file_dialog_common.h"

#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include <filesystem>
#include <string>

#include <native/file_dialog.h>
#include <native/directory_dialog.h>
#include "../../file_filter_match.h"

#include "globals.h"

namespace
{
    // Convert portable UTF-8 text into an autoreleased NSString.
    NSString *string_from_utf8(const std::string &value) {
        return [NSString stringWithUTF8String:value.c_str()];
    }

    // Convert portable extension filters into AppKit content types.
    NSArray<UTType *> *allowed_content_types(const native::file_filter &filter) {
        NSMutableArray<UTType *> *types = [NSMutableArray array];
        for (const auto &pattern : filter.patterns) {
            // Arbitrary filename wildcards use the delegate, not an
            // incomplete list of UTTypes that would hide valid matches.
            if (pattern.rfind("*.", 0) != 0) return @[];
            const auto extension = pattern.substr(2);
            if (extension.empty() || extension.find_first_of("*?") != std::string::npos)
                return @[];
            UTType *type = [UTType typeWithFilenameExtension:string_from_utf8(extension)];
            if (!type) return @[];
            if (![types containsObject:type]) [types addObject:type];
        }
        return types;
    }
} // namespace

// The panel retains its native accessory view, which also owns the delegate
// state. No global filter state or native types enter the public dialog API.
@interface native_file_filter_accessory : NSView <NSOpenSavePanelDelegate> {
    std::vector<native::file_filter> _filters;
    NSSavePanel *_panel;
    NSPopUpButton *_choices;
}
- (id)initWithPanel:(NSSavePanel *)panel filters:(const std::vector<native::file_filter> &)filters;
- (void)selectFilter:(id)sender;
@end

@implementation native_file_filter_accessory
- (id)initWithPanel:(NSSavePanel *)panel filters:(const std::vector<native::file_filter> &)filters {
    self = [super initWithFrame:NSMakeRect(0, 0, 420, 32)];
    if (self) {
        _panel = panel;
        _filters = filters;
        NSTextField *label = [NSTextField labelWithString:@"File type:"];
        [label setFrame:NSMakeRect(0, 7, 78, 20)];
        [self addSubview:label];
        _choices = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(82, 2, 338, 28)
            pullsDown:NO];
        [_choices setAutoresizingMask:NSViewWidthSizable];
        [_choices setAccessibilityLabel:@"File type"];
        for (const auto &filter : filters) {
            std::string title = filter.name;
            std::string patterns;
            for (const auto &pattern : filter.patterns) {
                if (!patterns.empty()) patterns += "; ";
                patterns += pattern;
            }
            if (!title.empty()) title += " (" + patterns + ")";
            else title = patterns;
            [_choices addItemWithTitle:string_from_utf8(title)];
        }
        [_choices setTarget:self];
        [_choices setAction:@selector(selectFilter:)];
        [self addSubview:_choices];
        [_choices release];
    }
    return self;
}
- (void)selectFilter:(id)sender {
    (void)sender;
    const NSInteger selected = [_choices indexOfSelectedItem];
    if (selected < 0 || static_cast<std::size_t>(selected) >= _filters.size()) return;
    [_panel setAllowedContentTypes:allowed_content_types(_filters[selected])];
    [_panel validateVisibleColumns];
}
- (BOOL)panel:(id)sender shouldEnableURL:(NSURL *)url {
    (void)sender;
    NSNumber *directory = nil;
    [url getResourceValue:&directory forKey:NSURLIsDirectoryKey error:nil];
    if ([directory boolValue]) return YES;
    const NSInteger selected = [_choices indexOfSelectedItem];
    if (selected < 0 || static_cast<std::size_t>(selected) >= _filters.size()) return YES;
    const char *leaf = [[url lastPathComponent] UTF8String];
    if (!leaf) return NO;
    for (const auto &pattern : _filters[selected].patterns)
        if (native::detail::matches_file_pattern(pattern, leaf)) return YES;
    return NO;
}
@end

namespace mac
{
    void configure_file_panel(
        NSSavePanel *panel, const native::file_dialog &dialog) {
        if (!panel)
            return;

        NSString *title = string_from_utf8(dialog.get_title());
        if (title)
            [panel setTitle:title];
        [panel setCanCreateDirectories:YES];

        if (!dialog.get_initial_path().empty()) {
            std::filesystem::path initial = dialog.get_initial_path();
            std::error_code error;
            if (!std::filesystem::is_directory(initial, error))
                initial = initial.parent_path();
            NSString *path = string_from_utf8(initial.string());
            NSURL *url = [NSURL fileURLWithPath:path
                                   isDirectory:YES];
            if (url)
                [panel setDirectoryURL:url];
        }

        if (!dynamic_cast<const native::directory_dialog *>(&dialog) &&
            !dialog.get_filters().empty()) {
            auto *accessory = [[native_file_filter_accessory alloc]
                initWithPanel:panel filters:dialog.get_filters()];
            [panel setAccessoryView:accessory];
            [panel setDelegate:accessory];
            [accessory selectFilter:nil];
            [accessory release];
            if ([panel isKindOfClass:[NSOpenPanel class]])
                [(NSOpenPanel *)panel setAccessoryViewDisclosed:YES];
        }
    }

    std::filesystem::path path_from_url(NSURL *url) {
        if (!url)
            return {};
        const char *path = [[url path] fileSystemRepresentation];
        return path ? std::filesystem::path(path)
                    : std::filesystem::path();
    }

} // namespace mac

namespace native
{
    void file_dialog::cancel_native_dialog() {
        auto *self = this;
        NSSavePanel *panel =
            mac::file_dialog_bindings.object_from_handle(self);
        if (!panel)
            return;

        mac::file_dialog_bindings.unregister_by_handle(self);
        [panel cancel:nil];
        [panel orderOut:nil];
        [panel release];
    }
} // namespace native
