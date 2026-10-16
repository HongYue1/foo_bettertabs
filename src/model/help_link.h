#pragma once

// The help page (docs/foo_bettertabs.html, installed next to the DLL): its sections, its address
// and the command line that opens it in the default browser. Pure code, no Windows calls, so
// test/help_test.cpp can run it offline; configure_dialog.cpp finds the files and starts the
// browser.

#include <cstddef>
#include <string>
#include <string_view>

namespace bettertabs::help_link {

constexpr std::wstring_view file_name = L"foo_bettertabs.html";

//! The section for each page of the Configure dialog, in tab order (page_ids there). The help
//! page has an element with each of these ids.
constexpr std::wstring_view page_sections[] = {L"strip", L"look",      L"hover",  L"colours", L"fonts",
                                               L"tabs",  L"animation", L"panels", L"input",   L"visibility"};
//! Titles and conditions: the Help beside a tab's title.
constexpr std::wstring_view title_formatting_section = L"title-formatting";

//! A file URL for a Windows path, C:\dir\file.html or \\server\share\file.html (with or without
//! \\?\ or \\?\UNC\ in front), then #section unless that is empty. Every character but letters,
//! digits, - . _ ~ and the separators is percent-encoded as UTF-8, so spaces, # and any script
//! survive the trip to the browser.
[[nodiscard]] inline std::wstring file_url(std::wstring_view path, std::wstring_view section = {}) {
    constexpr std::wstring_view long_unc = L"\\\\?\\UNC\\";
    constexpr std::wstring_view long_path = L"\\\\?\\";
    std::wstring_view rest = path;
    std::wstring url = L"file:///";
    if (rest.substr(0, long_unc.size()) == long_unc) {
        rest.remove_prefix(long_unc.size());
        url = L"file://";
    } else if (rest.substr(0, long_path.size()) == long_path) {
        rest.remove_prefix(long_path.size());
    } else if (rest.substr(0, 2) == L"\\\\") {
        rest.remove_prefix(2);
        url = L"file://";
    }
    const auto byte = [&url](unsigned value) {
        constexpr wchar_t digits[] = L"0123456789ABCDEF";
        url += L'%';
        url += digits[(value >> 4) & 0xF];
        url += digits[value & 0xF];
    };
    const auto append = [&](std::wstring_view text, bool path_part) {
        for (std::size_t i = 0; i < text.size(); ++i) {
            const wchar_t c = text[i];
            if ((c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9') || c == L'-' ||
                c == L'.' || c == L'_' || c == L'~') {
                url += c;
                continue;
            }
            if (path_part && (c == L'\\' || c == L'/')) {
                url += L'/';
                continue;
            }
            if (path_part && c == L':') {
                url += c;
                continue;
            }
            // UTF-16 to UTF-8. A lone surrogate becomes U+FFFD.
            unsigned code = c;
            if (c >= 0xD800 && c <= 0xDBFF && i + 1 < text.size() && text[i + 1] >= 0xDC00 && text[i + 1] <= 0xDFFF) {
                code = 0x10000u + ((c - 0xD800u) << 10) + (text[i + 1] - 0xDC00u);
                ++i;
            } else if (c >= 0xD800 && c <= 0xDFFF) {
                code = 0xFFFD;
            }
            if (code < 0x80) {
                byte(code);
            } else if (code < 0x800) {
                byte(0xC0 | (code >> 6));
                byte(0x80 | (code & 0x3F));
            } else if (code < 0x10000) {
                byte(0xE0 | (code >> 12));
                byte(0x80 | ((code >> 6) & 0x3F));
                byte(0x80 | (code & 0x3F));
            } else {
                byte(0xF0 | (code >> 18));
                byte(0x80 | ((code >> 12) & 0x3F));
                byte(0x80 | ((code >> 6) & 0x3F));
                byte(0x80 | (code & 0x3F));
            }
        }
    };
    append(rest, true);
    if (!section.empty()) {
        url += L'#';
        append(section, false);
    }
    return url;
}

//! The command line that opens `url`, from a browser's open command as registered for http
//! ("C:\...\browser.exe" --single-argument %1, say): %0, %1, %L and %l become the URL, %* and
//! the other %digit nothing, %% one %. Anything else stays as it is. A command with no place for
//! the URL gets it at the end, quoted.
[[nodiscard]] inline std::wstring browser_command(std::wstring_view command, std::wstring_view url) {
    std::wstring line;
    bool placed = false;
    for (std::size_t i = 0; i < command.size(); ++i) {
        const wchar_t c = command[i];
        const wchar_t next = i + 1 < command.size() ? command[i + 1] : L'\0';
        if (c != L'%' || next == L'\0') {
            line += c;
        } else if (next == L'0' || next == L'1' || next == L'L' || next == L'l') {
            line += url;
            placed = true;
            ++i;
        } else if (next == L'*' || (next >= L'2' && next <= L'9')) {
            ++i;
        } else if (next == L'%') {
            line += L'%';
            ++i;
        } else {
            line += c;
        }
    }
    if (!placed) {
        while (!line.empty() && line.back() == L' ') line.pop_back();
        line += L" \"";
        line += url;
        line += L'"';
    }
    return line;
}

} // namespace bettertabs::help_link
