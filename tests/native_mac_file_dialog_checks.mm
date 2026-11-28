//
// Checks native AppKit file-type choices, wildcard alternatives and folders.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#import <AppKit/AppKit.h>
#include <native.h>
#include "../lib/native/platforms/mac/file_dialog_common.h"
#include <chrono>
#include <fstream>
#include <stdexcept>

namespace
{
    void expect(bool value, const char *message) {
        if (!value) throw std::runtime_error(message);
    }
}

// Configure real panels without entering a blocking save transaction.
void native_mac_file_dialog_checks(native::app_wnd &root) {
    namespace fs = std::filesystem;
    const auto fixture = fs::temp_directory_path() /
        ("native-file-dialog-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(fixture / "folder.bin");
    struct cleanup {
        fs::path path;
        ~cleanup() { std::error_code error; fs::remove_all(path, error); }
    } remove_fixture{fixture};
    for (const auto *name : {"notes.txt", "README.md", "image.png", "README"})
        std::ofstream(fixture / name) << "fixture";
    native::open_file_dialog open(root);
    native::save_file_dialog save(root);
    for (auto *dialog : std::vector<native::file_dialog *>{&open, &save}) {
        dialog->set_initial_path(fixture).set_filters({
            {"Text", {"*.txt;*.md"}}, {"Readme", {"README*"}}, {"All files", {"*.*"}}});
        NSSavePanel *panel = dialog == &open ? [NSOpenPanel openPanel] : [NSSavePanel savePanel];
        mac::configure_file_panel(panel, *dialog);
        NSPopUpButton *choices = nil;
        for (NSView *view in [[panel accessoryView] subviews])
            if ([view isKindOfClass:[NSPopUpButton class]]) choices = (NSPopUpButton *)view;
        expect(choices && [choices numberOfItems] == 3,
            "AppKit exposes each named file-filter group in native controls");
        const auto enabled = [&](const char *name) {
            NSURL *url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:
                (fixture / name).c_str()]];
            return [[panel delegate] panel:panel shouldEnableURL:url];
        };
        expect(enabled("notes.txt") && enabled("README.md") && !enabled("image.png") &&
            enabled("folder.bin") && [[panel allowedContentTypes] count] == 2,
            "compound extensions filter files while preserving directory navigation");
        [choices selectItemAtIndex:1];
        [choices sendAction:[choices action] to:[choices target]];
        expect(enabled("README") && enabled("README.md") && !enabled("notes.txt") &&
            [[panel allowedContentTypes] count] == 0,
            "arbitrary wildcard groups do not inherit restrictive extension UTTypes");
        [choices selectItemAtIndex:2];
        [choices sendAction:[choices action] to:[choices target]];
        expect(enabled("README") && enabled("image.png"),
            "all-files choice includes extensionless names and clears prior restrictions");
        [panel setDelegate:nil];
        [panel setAccessoryView:nil];
    }
    native::directory_dialog directory(root);
    directory.set_filters({{"Ignored", {"*.txt"}}});
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    mac::configure_file_panel(panel, directory);
    expect(![panel accessoryView] && [[panel allowedContentTypes] count] == 0,
        "folder panels ignore inherited filename filters");
}
