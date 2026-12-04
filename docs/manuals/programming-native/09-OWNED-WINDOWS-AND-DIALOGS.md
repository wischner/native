# Chapter 9: Owned Windows and File Dialogs

Ordinary child controls are clipped to their parent client rectangle and are
positioned by its layout. An owned top-level window is different: it has its
own screen rectangle and native top-level resource while remaining associated
with an application window.

Native exposes two concrete ownership policies:

- `modeless_wnd` leaves its owner and owned siblings interactive. Use it for
  inspectors, palettes, and auxiliary document views.
- `modal_wnd` takes focus and blocks input to its owner branch until it
  closes. Use it as the base for application dialogs.

Both classes derive from `owned_wnd`, which derives from `app_wnd`. Their
`get_owner()` pointer is non-owning. `get_parent()` remains null because an
owned top-level window is not a child control and does not enter the owner's
layout.

On Windows and GTK Wayland/elementary, modeless windows stack independently:
activating the main window
can bring it in front of a modeless window. This does not change `get_owner()`,
owned-window cleanup, or exclusion while an owner-modal dialog is open.

On OPEN LOOK, opening an owned window focuses its first eligible positive
tab-order control after the window manager maps it. Hidden, disabled and
uncreated controls are skipped. Reopening repeats this selection; showing
an already-visible window preserves its current focus. With no eligible
tab stops, focus is unchanged. Other backends retain their existing behavior.

## Build owned windows step by step

1. Keep a modeless palette and a modal dialog as members of their owner.
2. Give the custom dialog its own button objects and repeatable create handler.
3. Create, center, and show an owned window from an owner command.
4. Try Palette: both windows remain interactive. Try Confirm: the owner is
   blocked until Accept, Cancel, or the dialog's close button finishes it.
5. Open the dialog again to check that its native children are recreated.

This is a separate complete program from the file-chooser example below:

```cpp
//
// Opens a reusable modeless palette and an owner-modal custom dialog.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include <native.h>

class confirmation_window : public native::modal_wnd {
public:
    // The dialog owns its buttons while borrowing its top-level owner.
    explicit confirmation_window(native::app_wnd &owner)
        : modal_wnd(owner, "Confirm", native::rect(100, 100, 400, 180)) {
        _accept.on_click.connect([this] {
            close(native::dialog_result::accepted);
            return true;
        });
        _cancel.on_click.connect([this] {
            close(native::dialog_result::cancelled);
            return true;
        });
        on_wnd_create.connect([this] {
            attach(_accept);
            attach(_cancel);
            return true;
        });
    }
private:
    native::button _accept{"Accept", 20, 50, 150, 32};
    native::button _cancel{"Cancel", 190, 50, 150, 32};

    // This runs on every new native session for the retained dialog object.
    void attach(native::wnd &child) {
        child.set_parent(this);
        child.create();
        child.show();
    }
};

class owner_window : public native::app_wnd {
public:
    // Owned windows outlive their native sessions and can be reopened.
    owner_window()
        : app_wnd("Owned windows", 80, 80, 520, 260),
          _palette(*this, "Palette", native::rect(100, 100, 280, 180)),
          _confirmation(*this) {
        _show_palette.on_click.connect([this] {
            _palette.create();
            _palette.center_to_parent();
            _palette.show();
            return true;
        });
        _show_confirmation.on_click.connect([this] {
            _confirmation.create();
            _confirmation.center_to_parent();
            _confirmation.show();
            return true;
        });
        _confirmation.on_modal_close.connect([this](native::dialog_result result) {
            set_title(result == native::dialog_result::accepted
                ? "Accepted" : "Cancelled");
            return true;
        });
        on_wnd_create.connect([this] {
            attach(_show_palette);
            attach(_show_confirmation);
            return true;
        });
    }
private:
    native::button _show_palette{"Palette", 20, 20, 180, 32};
    native::button _show_confirmation{"Confirm", 220, 20, 180, 32};
    native::modeless_wnd _palette;
    confirmation_window _confirmation;

    // Create only owner controls here; owned windows open from commands.
    void attach(native::wnd &child) {
        child.set_parent(this);
        child.create();
        child.show();
    }
};

// Keep owner and both owned C++ windows alive until the event loop exits.
int program(int, char **) {
    owner_window window;
    return native::app::run(window);
}
```

## A modeless owned window

1. Keep owned windows and dialog objects alive in the owning application.
2. Create the owner before creating an owned top-level window.
3. Call `create()` and `show()` to begin a session.
4. Read a modal result in `on_modal_close`; recreate its native resource before reuse.

Derive a reusable window in the same way as an application window:

```cpp
class inspector_window final : public native::modeless_wnd
{
public:
    explicit inspector_window(native::app_wnd &owner)
        : native::modeless_wnd(
              owner,
              "Inspector",
              native::rect(720, 100, 280, 480)) {}
};
```

Keep the inspector object alive, then create and show it after its owner has
been created:

```cpp
inspector_window inspector(window);
window.create();
window.show();
inspector.create();
inspector.show();
```

Controls inside a modeless window are ordinary live controls. Closing the
inspector returns focus to its owner, so the first subsequent button click is
delivered normally.

Call `center_to_parent()` before or after native creation to center an owned
window over its owner. The method updates the cached screen position and, for
an already-created window, moves the native window immediately:

```cpp
inspector.center_to_parent();
```

Calling it on a main window with no owner is a no-op. Centering follows the
top-level owner relationship, not child-control parenting.

`app::run()` normally creates and shows the main window, so application code
usually creates owned windows from the owner's `on_wnd_create` signal or from
a later command handler.

## A modal window

`modal_wnd::show()` begins an owner-modal session. The application event loop
continues to dispatch painting and system events, but blocked windows cannot
receive user input. Native does not expose a nested modal event loop.

Close a dialog with one final result:

```cpp
dialog.close(native::dialog_result::accepted);
dialog.close(native::dialog_result::cancelled);
```

Only one of these calls belongs to a session. Closing through the window
manager or destroying an unfinished dialog produces `cancelled`.
`on_modal_close` is emitted exactly once and `get_result()` retains the final
result. Closing also destroys the dialog's native resource, so call
`create()` again before reusing the C++ object for another session.

```cpp
class confirm_window final : public native::modal_wnd
{
public:
    explicit confirm_window(native::app_wnd &owner)
        : native::modal_wnd(
              owner,
              "Confirm",
              native::rect(260, 180, 360, 160)) {}
};

confirm_window dialog(window);
dialog.on_modal_close.connect(
    [](native::dialog_result result) {
        return result == native::dialog_result::accepted;
    });
dialog.create();
dialog.show();
```

Several dialogs owned by the same `app_wnd` form a modal stack. The newest
shown dialog receives input. Closing it restores the previous dialog; closing
the last one restores the owner and its modeless windows.

## Standard file dialogs

`open_file_dialog`, `save_file_dialog`, and `directory_dialog` apply the
modal-window contract to the standard chooser supplied by each platform or
toolkit. They are logical windows: they have an owner, lifecycle, result, and
completion signal, but no paintable client rectangle.

Keep a chooser as a member rather than a local variable. Some backends finish
from a later native event, while others finish before `show()` returns.

```cpp
//
// Demonstrates reusable standard open and save file dialogs.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <string>

#include <native.h>

class file_window : public native::app_wnd
{
public:
    file_window()
        : native::app_wnd(
              "File Dialogs", 100, 100, 460, 220),
          _open_button("Open...", 20, 20, 100, 32),
          _save_button("Save...", 140, 20, 100, 32),
          _open(*this, "Open image"),
          _save(*this, "Save image") {
        _open.set_filters({
            {"Images", {"*.png", "*.jpg", "*.jpeg"}},
            {"All files", {"*"}}
        });
        _open.set_allow_multiple(true);

        _save.set_filters({{"PNG image", {"*.png"}}});
        _save.set_suggested_name("drawing")
             .set_default_extension("png")
             .set_confirm_overwrite(true);

        on_wnd_create.connect(this, &file_window::on_create);
        on_wnd_paint.connect(this, &file_window::on_paint);
        _open_button.on_click.connect(
            this, &file_window::on_open);
        _save_button.on_click.connect(
            this, &file_window::on_save);
        _open.on_modal_close.connect(
            this, &file_window::on_open_close);
        _save.on_modal_close.connect(
            this, &file_window::on_save_close);
    }

private:
    native::button _open_button;
    native::button _save_button;
    native::open_file_dialog _open;
    native::save_file_dialog _save;
    std::string _status = "Choose a command.";

    void attach(native::wnd &control) {
        control.set_parent(this);
        control.create();
        control.show();
    }

    bool on_create() {
        attach(_open_button);
        attach(_save_button);
        return true;
    }

    bool on_open() {
        _open.create();
        _open.show();
        return true;
    }

    bool on_save() {
        _save.create();
        _save.show();
        return true;
    }

    bool on_open_close(native::dialog_result result) {
        _status = result == native::dialog_result::accepted
            ? "Open: " + _open.get_path().string()
            : "Open cancelled";
        invalidate();
        return true;
    }

    bool on_save_close(native::dialog_result result) {
        _status = result == native::dialog_result::accepted
            ? "Save: " + _save.get_path().string()
            : "Save cancelled";
        invalidate();
        return true;
    }

    bool on_paint(native::wnd_paint_event event) {
        event.g.draw_text(_status, native::point(20, 90));
        return true;
    }
};

int program(int, char **) {
    file_window window;
    return native::app::run(window);
}
```

`get_path()` returns the first accepted path. `get_paths()` returns every path
in chooser order. `set_initial_path()` sets the starting location;
`file_filter` groups provide display names and wildcard patterns. Paths are
`std::filesystem::path`; labels and filter patterns are UTF-8 text. Both
`{"Text", {"*.txt", "*.md"}}` and `{"Text", {"*.txt;*.md"}}` work. Setters split
semicolon lists and trim surrounding whitespace; `get_filters()` returns the
normalized patterns. An empty group or `*.*` means every file, including names
without an extension.

Windows, GTK/elementary and Mac expose named filter choices. Other selectors
combine all groups into one mask; adding an All files group there permits every
file. GEM and Motif expose an editable mask. OPEN LOOK open panels keep
nonmatches visible but disabled; save panels omit nonmatches and keep matching
file rows inactive for reference while the destination name is typed. Directory navigation is unaffected; folder-selection mode ignores
filename filters. Use [File dialog UAT](../../uat/FILE-DIALOGS.md) to verify
these behaviors through `vision --uat-files <directory>`.

The open chooser can request multiple selection. SDL2's browser accepts
Ctrl/Shift row selection and also returns several folders from a multiple
directory request. OpenMotif switches the FileSelectionBox list to extended
selection and returns every selected file. The Athena, XView, WINGs, and GEM
selectors return one path because their standard selectors are
single-selection widgets.
The save chooser can suggest a name, append a default extension, and request
overwrite confirmation. Platforms that always protect existing files retain
their native safeguard. If the adapter adds a suffix after native selection,
it checks replacement against that completed path before reporting success.

## Chooser used by each backend

| Backend | Standard chooser |
| --- | --- |
| GTK4 / elementary | Native asynchronous `GtkFileDialog` |
| Windows | Common Item Dialog |
| macOS | `NSOpenPanel` and `NSSavePanel` |
| Haiku | `BFilePanel` |
| OpenMotif | `XmFileSelectionBox` |
| OPEN LOOK | XView `File_chooser` |
| Window Maker | WINGs `WMOpenPanel` and `WMSavePanel` |
| GEMix | GEM SDK extended file/save/folder selectors; SDK-owned placement |
| X11/Athena | Parent-centered Athena-widget browser |
| SDL2 | Themed Native C++ filesystem browser |

GEM selectors and alerts use the SDK's own placement and mandatory save
overwrite confirmation. Native retains its portable owner-modal lifecycle.
For a custom painted dialog, measure the stock control font when choosing its
size. Vision's modal example fits all message lines before centering the
window, keeping monospaced GEM text inside the client area.

Athena and SDL2 have no standard file chooser of their own. X11 can always use
its fallback browser because that browser is composed entirely from Athena
widgets. SDL2 consistently opens Native's themed C++ filesystem browser. It supports
open, save, and folder modes with a compact Places table, native-or-generic PNG
file icons, icon-only back/forward/up navigation, and a horizontal breadcrumb.
The main Name/Type/Size table scrolls continuously with arrows, a trough,
wheel input, and a draggable thumb; it is not paginated. Double-click the
breadcrumb to toggle direct path entry, or use Ctrl+L. Double-click the path
editor to return to the breadcrumb. File modes expose a separate filename
field, and Ctrl+H toggles dot-prefixed hidden entries. The browser validates
the selected path, applies file filters, adds the default save extension before
overwrite confirmation, and restores its owner after acceptance or
cancellation.

Desktop-helper choosers complete synchronously: their accepted/cancelled
signal may run before `show()` returns. After that return the logical dialog
is destroyed and `get_visible()` is false, so reusable code should observe
`on_modal_close` and call `create()` again for the next session.

The XView chooser is an owner-modal native OPEN LOOK command frame. It keeps
directories visible while applying filename filters, performs directory
navigation inside the chooser, and uses the same `dialog_result` completion
contract as every other backend.

The WINGs chooser is the toolkit's standard owner-modal browser panel. It
navigates directories and edits the selected leaf using native WINGs widgets.
WINGs 0.96 returns one path, so a multiple-selection request degrades to a
single accepted path.

`directory_dialog` uses the corresponding folder-selection mode of each
standard chooser. Its `set_allow_multiple()` request is preserved where the
native panel supports it and conservatively returns one folder on older
single-path selectors.

Next: [Graphics, images, fonts, and themes](10-GRAPHICS-IMAGES-FONTS-THEMES.md).

## Callback teardown

A callback may destroy its native resource or delete its C++ receiver. Once it
does, application code must stop using the receiver and any borrowed drawer.
The library checks the original generation before later paint/presentation
stages. Modal close notification runs after native teardown and peer release,
so its handler may safely create a new dialog generation. Backend test evidence
for these paths is recorded in the feature matrix and ADJUST.md.

Modal windows center over their owner when a show session begins. Standard
Win32 and Haiku dialogs also center their final native frame over that owner.
On Wayland, the compositor places owner-modal transient windows.
