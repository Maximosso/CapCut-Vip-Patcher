#include "launcher/Tui.hpp"

#include <iostream>
#include <string>

namespace launcher {

namespace {

const char* kReset = "\x1b[0m";
const char* kBold = "\x1b[1m";
const char* kDim = "\x1b[90m";
const char* kRed = "\x1b[91m";
const char* kGreen = "\x1b[92m";
const char* kYellow = "\x1b[93m";
const char* kCyan = "\x1b[96m";
const char* kWhite = "\x1b[97m";
const char* kMagenta = "\x1b[95m";

const char* kSpinnerFrames[] = {"⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"};

constexpr int kSpinnerCount = 10;

}

Tui::Tui() = default;

Tui::~Tui() {
    showCursor();
    if (modeSaved_ && output_ != nullptr && output_ != INVALID_HANDLE_VALUE) {
        SetConsoleMode(output_, originalMode_);
    }
}

void Tui::setup() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    output_ = GetStdHandle(STD_OUTPUT_HANDLE);
    input_ = GetStdHandle(STD_INPUT_HANDLE);
    if (output_ != nullptr && output_ != INVALID_HANDLE_VALUE && GetConsoleMode(output_, &originalMode_)) {
        modeSaved_ = true;
        SetConsoleMode(output_, originalMode_ | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
}

void Tui::write(const std::string& text) const {
    std::cout << text << std::flush;
}

void Tui::hideCursor() {
    write("\x1b[?25l");
}

void Tui::showCursor() {
    write("\x1b[?25h");
}

void Tui::clear() {
    write("\x1b[2J\x1b[3J\x1b[H");
}

std::string Tui::horizontal() const {
    std::string line;
    for (int i = 0; i < width_; ++i) {
        line += "\xe2\x94\x80";
    }
    return line;
}

void Tui::header() {
    const std::string line = horizontal();
    write(std::string("  ") + kCyan + "╭" + line + "╮" + kReset + "\n");
    write(std::string("  ") + kCyan + "│" + kReset + " " + kBold + kWhite + "CapCut VIP Patcher" + kReset +
          "\n");
    write(std::string("  ") + kCyan + "│" + kReset + " " + kDim +
          "runtime memory patcher  ·  signature based  ·  disk safe" + kReset + "\n");
    write(std::string("  ") + kCyan + "╰" + line + "╯" + kReset + "\n");
}

void Tui::footer(bool success) {
    const std::string line = horizontal();
    const char* color = success ? kGreen : kRed;
    const std::string status = success ? "  CapCut is ready with VIP features" : "  Patching did not complete";
    write("\n  " + std::string(color) + "╭" + line + "╮" + kReset + "\n");
    write(std::string("  ") + color + "│" + kReset + kBold + status + kReset + "\n");
    write(std::string("  ") + color + "╰" + line + "╯" + kReset + "\n");
}

void Tui::clearLine() {
    write("\r\x1b[2K");
}

void Tui::section(const std::string& title) {
    write("\n  " + std::string(kBold) + kMagenta + "◆ " + title + kReset + "\n");
}

void Tui::keyValue(const std::string& key, const std::string& value) {
    write("  " + std::string(kDim) + key + kReset + "  " + kWhite + value + kReset + "\n");
}

void Tui::info(const std::string& text) {
    write("  " + std::string(kCyan) + "•" + kReset + " " + text + "\n");
}

void Tui::ok(const std::string& text) {
    write("  " + std::string(kGreen) + kBold + "✔" + kReset + " " + text + "\n");
}

void Tui::warn(const std::string& text) {
    write("  " + std::string(kYellow) + "▲" + kReset + " " + text + "\n");
}

void Tui::fail(const std::string& text) {
    write("  " + std::string(kRed) + kBold + "✖" + kReset + " " + text + "\n");
}

void Tui::dim(const std::string& text) {
    write("  " + std::string(kDim) + text + kReset + "\n");
}

void Tui::item(bool good, const std::string& name, const std::string& detail, bool dimmed) {
    const char* iconColor = good ? kGreen : (dimmed ? kDim : kYellow);
    const char* icon = good ? "✔" : "·";
    std::string line = std::string("  ") + iconColor + icon + kReset + " ";
    line += good ? std::string(kWhite) + name + kReset : std::string(kDim) + name + kReset;
    if (!detail.empty()) {
        line += std::string("  ") + kDim + detail + kReset;
    }
    write(line + "\n");
}

void Tui::spinner(const std::string& label, int frame) {
    const char* glyph = kSpinnerFrames[((frame % kSpinnerCount) + kSpinnerCount) % kSpinnerCount];
    write("\r\x1b[2K  " + std::string(kCyan) + glyph + kReset + " " + label);
}

void Tui::finishSpinner(const std::string& label, const std::string& status, bool good) {
    const char* color = good ? kGreen : kRed;
    const char* icon = good ? "✔" : "✖";
    write("\r\x1b[2K  " + std::string(color) + kBold + icon + kReset + " " + label + "  " + kDim + status +
          kReset + "\n");
}

void Tui::blank() {
    write("\n");
}

void Tui::pause() {
    showCursor();
    write("\n  " + std::string(kDim) + "Press Enter to close" + kReset + " ");
    std::string line;
    std::getline(std::cin, line);
}

std::string Tui::toUtf8(const std::wstring& text) {
    if (text.empty()) {
        return {};
    }
    const int needed = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                           nullptr, 0, nullptr, nullptr);
    if (needed <= 0) {
        return {};
    }
    std::string out(static_cast<std::size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), needed,
                        nullptr, nullptr);
    return out;
}

}
