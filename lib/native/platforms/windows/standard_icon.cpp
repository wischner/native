//
// Resolves standard command artwork from the Windows command-glyph fonts
// used by WinUI command bars: Segoe Fluent Icons, else Segoe MDL2 Assets.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include <native/graphics.h>
#include <native/standard_icon.h>

#include <windows.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

namespace
{
    constexpr int icon_size = 24;
    constexpr int glyph_size = 20;

    // Return the WinUI Symbol glyph for one command.
    wchar_t glyph(native::standard_icon_id id) {
        using native::standard_icon_id;
        switch (id) {
        case standard_icon_id::file_new: return 0xE7C3;     // Page
        case standard_icon_id::file_open: return 0xE8E5;    // OpenFile
        case standard_icon_id::file_save: return 0xE74E;    // Save
        case standard_icon_id::file_save_as: return 0xE792; // SaveAs
        case standard_icon_id::file_close: return 0xE711;   // Cancel
        case standard_icon_id::cut: return 0xE8C6;
        case standard_icon_id::copy: return 0xE8C8;
        case standard_icon_id::paste: return 0xE77F;
        case standard_icon_id::undo: return 0xE7A7;
        case standard_icon_id::redo: return 0xE7A6;
        case standard_icon_id::print: return 0xE749;
        case standard_icon_id::find: return 0xE721;         // Search
        }
        return 0;
    }

    // Draw one glyph as white grayscale coverage when the face exists.
    bool draw_glyph(HDC dc, const wchar_t *face, wchar_t code) {
        HFONT font = CreateFontW(-glyph_size, 0, 0, 0, FW_NORMAL, FALSE, FALSE,
                                 FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                 DEFAULT_PITCH, face);
        if (!font) return false;
        HGDIOBJ previous = SelectObject(dc, font);
        wchar_t actual[LF_FACESIZE]{};
        GetTextFaceW(dc, LF_FACESIZE, actual);
        WORD index = 0xffff;
        // GDI substitutes missing faces; accept only the requested font.
        const bool present = lstrcmpiW(actual, face) == 0 &&
            GetGlyphIndicesW(dc, &code, 1, &index,
                             GGI_MARK_NONEXISTING_GLYPHS) != GDI_ERROR &&
            index != 0xffff;
        if (present) {
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, RGB(255, 255, 255));
            RECT bounds{0, 0, icon_size, icon_size};
            DrawTextW(dc, &code, 1, &bounds,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            GdiFlush();
        }
        SelectObject(dc, previous);
        DeleteObject(font);
        return present;
    }

    // Rasterize a command glyph in the system button-text colour.
    std::shared_ptr<const native::img> render(wchar_t code) {
        HDC screen = GetDC(nullptr);
        HDC dc = CreateCompatibleDC(screen);
        ReleaseDC(nullptr, screen);
        if (!dc) return {};
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = icon_size;
        info.bmiHeader.biHeight = -icon_size;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        void *bits = nullptr;
        HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits,
                                          nullptr, 0);
        std::shared_ptr<native::img> image;
        if (bitmap && bits) {
            HGDIOBJ previous = SelectObject(dc, bitmap);
            std::memset(bits, 0, std::size_t(icon_size) * icon_size * 4);
            if (draw_glyph(dc, L"Segoe Fluent Icons", code) ||
                draw_glyph(dc, L"Segoe MDL2 Assets", code)) {
                const COLORREF ink = GetSysColor(COLOR_BTNTEXT);
                const auto *pixels = static_cast<const std::uint8_t *>(bits);
                image = std::make_shared<native::img>(icon_size, icon_size);
                bool visible = false;
                for (int index = 0; index < icon_size * icon_size; ++index) {
                    // Grayscale anti-aliasing stores equal BGR coverage.
                    const std::uint8_t coverage = std::max({
                        pixels[index * 4], pixels[index * 4 + 1],
                        pixels[index * 4 + 2]});
                    image->pixels()[index] = native::rgba(
                        GetRValue(ink), GetGValue(ink), GetBValue(ink), coverage);
                    visible = visible || coverage != 0;
                }
                if (!visible) image.reset();
            }
            SelectObject(dc, previous);
        }
        if (bitmap) DeleteObject(bitmap);
        DeleteDC(dc);
        return image;
    }
} // namespace

namespace native
{
    std::shared_ptr<const img> standard_icon(standard_icon_id id) {
        // Glyph artwork is resolved once per command, on the UI thread.
        static std::array<std::shared_ptr<const img>, 12> cache;
        static std::array<bool, 12> resolved{};
        const auto index = static_cast<std::size_t>(id);
        if (index >= cache.size()) return {};
        if (!resolved[index]) {
            const wchar_t code = glyph(id);
            cache[index] = code ? render(code) : nullptr;
            resolved[index] = true;
        }
        return cache[index];
    }
} // namespace native
