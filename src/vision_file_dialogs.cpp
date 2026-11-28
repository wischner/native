//
// Exercises standard file panels through the public Native API.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include "vision_file_dialogs.h"
#include <native.h>

namespace
{
    class file_dialog_window final : public native::app_wnd
    {
    public:
        explicit file_dialog_window(const std::filesystem::path &initial)
            : app_wnd("Vision File Dialogs", 80, 80, 680, 300),
              _open(*this, "Open documents"), _save(*this, "Save document"),
              _folder(*this, "Select folder") {
            _types.set_items({"Text (*.txt;*.md)", "Images (*.png;*.jpg)",
                "Text and images", "All files (*.*)"}).set_selected_index(0);
            _result.set_read_only(true);
            for (auto *dialog : std::vector<native::file_dialog *>{&_open, &_save, &_folder}) {
                dialog->set_initial_path(initial);
                dialog->on_modal_close.connect([this, dialog](native::dialog_result result) {
                    std::string text = result == native::dialog_result::accepted
                        ? "Selected:" : "Cancelled";
                    for (const auto &path : dialog->get_paths()) text += "\n" + path.string();
                    _result.set_text(text);
                    return true;
                });
            }
            _save.set_suggested_name("Untitled.txt").set_default_extension("txt");
            _open_button.on_click.connect([this] {
                configure(_open);
                _open.set_allow_multiple(_multiple.get_checked());
                _open.create(); _open.show(); return true;
            });
            _save_button.on_click.connect([this] {
                configure(_save);
                _save.create(); _save.show(); return true;
            });
            _folder_button.on_click.connect([this] {
                _folder.set_allow_multiple(_multiple.get_checked());
                _folder.create(); _folder.show(); return true;
            });
            on_wnd_create.connect([this] {
                for (auto *control : std::vector<native::wnd *>{&_types, &_multiple,
                         &_open_button, &_save_button, &_folder_button, &_result}) {
                    control->set_parent(this); control->create(); control->show();
                }
                return true;
            });
        }
    private:
        native::combo_box _types{{}, native::combo_box_style::drop_down_list,
            20, 20, 360, 30};
        native::check _multiple{"Allow multiple selection", 400, 20, 250, 30};
        native::button _open_button{"Open file…", 20, 70, 190, 32};
        native::button _save_button{"Save file…", 230, 70, 190, 32};
        native::button _folder_button{"Select folder…", 440, 70, 210, 32};
        native::text_edit _result{"Choose a filter, then open a dialog.",
            native::text_edit_mode::multi_line, 20, 122, 630, 150};
        native::open_file_dialog _open;
        native::save_file_dialog _save;
        native::directory_dialog _folder;

        // Include both compound and separate patterns in the same fixture.
        void configure(native::file_dialog &dialog) {
            switch (_types.get_selected_index()) {
            case 0: dialog.set_filters({{"Text", {"*.txt;*.md"}}}); break;
            case 1: dialog.set_filters({{"Images", {"*.png", "*.jpg"}}}); break;
            case 2: dialog.set_filters({{"Text", {"*.txt;*.md"}},
                {"Images", {"*.png", "*.jpg"}}}); break;
            default: dialog.set_filters({{"All files", {"*.*"}}}); break;
            }
        }
    };
}

namespace vision
{
    int run_file_dialogs(const std::filesystem::path &initial) {
        file_dialog_window window(initial);
        return native::app::run(window);
    }
}
