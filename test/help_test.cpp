// Offline tests for src/model/help_link.h, and that the help page has every section the dialogs
// open. Run build_tests.bat (from the test folder: the page is ..\docs\foo_bettertabs.html).

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/model/help_link.h"

using namespace bettertabs;

namespace {

int g_failures = 0;

void check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_failures;
}

void url_tests() {
    using help_link::file_url;
    check(file_url(L"C:\\Program Files\\foobar2000\\foo_bettertabs.html") ==
              L"file:///C:/Program%20Files/foobar2000/foo_bettertabs.html",
          "drive path: slashes, a space encoded");
    check(file_url(L"C:\\fb\\foo_bettertabs.html", L"tabs") == L"file:///C:/fb/foo_bettertabs.html#tabs",
          "a section goes after #");
    check(file_url(L"C:\\fb\\foo_bettertabs.html", L"") == L"file:///C:/fb/foo_bettertabs.html", "no section, no #");
    check(file_url(L"\\\\server\\share\\a b\\f.html") == L"file://server/share/a%20b/f.html", "UNC path");
    check(file_url(L"\\\\?\\C:\\a\\f.html") == L"file:///C:/a/f.html", "\\\\?\\ in front of a drive path");
    check(file_url(L"\\\\?\\UNC\\server\\share\\f.html") == L"file://server/share/f.html", "\\\\?\\UNC\\ in front");
    check(file_url(L"C:\\M\u00fasica\\\u65e5\u672c\\#1%.html") ==
              L"file:///C:/M%C3%BAsica/%E6%97%A5%E6%9C%AC/%231%25.html",
          "UTF-8 percent-encoding, # and % encoded");
    check(file_url(L"C:\\\U0001F3B5.html") == L"file:///C:/%F0%9F%8E%B5.html", "a surrogate pair is one character");
    check(file_url(std::wstring(L"C:\\") + wchar_t(0xD800) + L".html") == L"file:///C:/%EF%BF%BD.html",
          "a lone surrogate becomes U+FFFD");
    check(file_url(L"C:\\a-b_c.d~e\\(x)&y;z.html") == L"file:///C:/a-b_c.d~e/%28x%29%26y%3Bz.html",
          "unreserved characters stay, the rest is encoded");
    check(file_url(L"C:/a/f.html", L"x/y") == L"file:///C:/a/f.html#x%2Fy", "a slash in the section is encoded");
}

void command_tests() {
    using help_link::browser_command;
    const std::wstring url = L"file:///C:/a%20b/f.html#tabs";
    check(browser_command(L"\"C:\\b\\chrome.exe\" --single-argument %1", url) ==
              L"\"C:\\b\\chrome.exe\" --single-argument " + url,
          "%1 becomes the URL");
    check(browser_command(L"\"C:\\f\\firefox.exe\" -osint -url \"%1\"", url) ==
              L"\"C:\\f\\firefox.exe\" -osint -url \"" + url + L"\"",
          "a quoted %1");
    check(browser_command(L"\"C:\\x\\b.exe\" %L %*", url) == L"\"C:\\x\\b.exe\" " + url + L" ", "%L, %* dropped");
    check(browser_command(L"b.exe %l %2", url) == L"b.exe " + url + L" ", "%l, %2 dropped");
    check(browser_command(L"b.exe %0", url) == L"b.exe " + url, "%0 is the URL too");
    check(browser_command(L"\"C:\\x\\b.exe\"", url) == L"\"C:\\x\\b.exe\" \"" + url + L"\"",
          "no %1: the URL is appended, quoted");
    check(browser_command(L"b.exe  ", url) == L"b.exe \"" + url + L"\"", "trailing spaces before an appended URL");
    check(browser_command(L"b.exe 100%% %1", url) == L"b.exe 100% " + url, "%% is one %");
    check(browser_command(L"b.exe %x %1 50%", url) == L"b.exe %x " + url + L" 50%", "other % stay as they are");
    check(browser_command(L"b.exe %1 %1", url) == L"b.exe " + url + L" " + url, "every %1");
}

void page_tests() {
    std::ifstream file("..\\docs\\foo_bettertabs.html", std::ios::binary);
    check(file.good(), "the help page is there");
    const std::string page{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    const auto has_id = [&page](std::wstring_view id) {
        std::string narrow;
        for (const wchar_t c : id) narrow += static_cast<char>(c);
        return page.find("id=\"" + narrow + "\"") != std::string::npos;
    };
    bool all = true;
    for (const std::wstring_view section : help_link::page_sections) {
        if (has_id(section)) continue;
        all = false;
        std::printf("      missing id=\"%ls\"\n", std::wstring(section).c_str());
    }
    check(all, "the page has a section for every Configure page");
    check(has_id(help_link::title_formatting_section), "the page has the title formatting section");
}

} // namespace

int main() {
    url_tests();
    command_tests();
    page_tests();
    std::printf("%s (%d failure(s))\n", g_failures == 0 ? "PASS" : "FAIL", g_failures);
    return g_failures == 0 ? 0 : 1;
}
