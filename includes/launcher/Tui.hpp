#pragma once

#include <string>

#include <windows.h>

namespace launcher {

class Tui {
public:
    Tui();
    ~Tui();

    Tui(const Tui&) = delete;
    Tui& operator=(const Tui&) = delete;

    void setup();
    void hideCursor();
    void showCursor();
    void clear();
    void header();
    void footer(bool success);
    void section(const std::string& title);
    void keyValue(const std::string& key, const std::string& value);
    void info(const std::string& text);
    void ok(const std::string& text);
    void warn(const std::string& text);
    void fail(const std::string& text);
    void dim(const std::string& text);
    void item(bool good, const std::string& name, const std::string& detail, bool dimmed);
    void spinner(const std::string& label, int frame);
    void finishSpinner(const std::string& label, const std::string& status, bool good);
    void clearLine();
    void blank();
    void pause();
    static std::string toUtf8(const std::wstring& text);

private:
    void write(const std::string& text) const;
    std::string horizontal() const;

    HANDLE output_ = nullptr;
    HANDLE input_ = nullptr;
    DWORD originalMode_ = 0;
    bool modeSaved_ = false;
    int width_ = 64;
};

}
