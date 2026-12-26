#include "launcher/Launcher.hpp"

#include <iomanip>
#include <sstream>
#include <string>

#include "launcher/Tui.hpp"
#include "patcher/Patcher.hpp"

namespace launcher {

namespace {

std::string hex(std::uintptr_t value) {
    std::ostringstream stream;
    stream << "0x" << std::hex << std::nouppercase << value;
    return stream.str();
}

std::string countLabel(std::size_t count, const std::string& singular, const std::string& plural) {
    return std::to_string(count) + " " + (count == 1 ? singular : plural);
}

}

int Launcher::run() {
    Tui tui;
    tui.setup();
    tui.hideCursor();
    tui.clear();
    tui.header();

    tui.section("Installation");
    const patcher::InstallInfo install = locator_.locate();
    if (!install.valid()) {
        tui.fail("CapCut installation not found");
        tui.dim("Looked for %LOCALAPPDATA%\\CapCut\\Apps\\<version>\\VECreator.dll");
        tui.footer(false);
        tui.pause();
        return 1;
    }
    tui.keyValue("Version", Tui::toUtf8(install.version));
    tui.keyValue("Install", Tui::toUtf8(install.appDir.wstring()));
    tui.keyValue("Engine", Tui::toUtf8(install.dllPath.wstring()));

    patcher::Patcher patcher;

    tui.section("Process");
    DWORD pid = patcher.findUiProcess();
    if (pid == 0) {
        if (!patcher.launch(install)) {
            tui.fail("Could not start CapCut");
            tui.footer(false);
            tui.pause();
            return 1;
        }
        pid = patcher.waitForUiProcess(90, [&tui](int frame) {
            tui.spinner("Starting CapCut and waiting for VECreator.dll", frame);
        });
        if (pid == 0) {
            tui.finishSpinner("Starting CapCut", "timed out", false);
            tui.footer(false);
            tui.pause();
            return 1;
        }
        tui.finishSpinner("CapCut started", "pid " + std::to_string(pid), true);
    } else {
        tui.ok("CapCut already running  ·  pid " + std::to_string(pid));
    }

    tui.section("Memory patches");
    tui.spinner("Scanning signatures and applying patches", 1);
    const patcher::PatchResult result = patcher.apply(pid);
    tui.clearLine();
    if (!result.success) {
        tui.fail(result.message);
        for (const patcher::TargetOutcome& outcome : result.outcomes) {
            tui.item(outcome.applied, outcome.name, outcome.detail, !outcome.applied);
        }
        tui.footer(false);
        tui.pause();
        return 1;
    }

    tui.keyValue("Module base", hex(result.moduleBase));
    tui.keyValue("Module size", hex(result.moduleSize));
    tui.blank();
    for (const patcher::TargetOutcome& outcome : result.outcomes) {
        tui.item(outcome.applied, outcome.name, outcome.detail, !outcome.applied);
    }
    tui.blank();
    if (result.markerApplied) {
        tui.ok("resource marker  vip_entrance -> pro_fortnite");
    } else if (result.markerAlreadyPatched) {
        tui.dim("resource marker already patched in this running instance");
    }

    tui.section("Result");
    if (result.alreadyPatched()) {
        tui.warn("All targets were already patched in this running CapCut instance");
    } else {
        tui.ok("Applied " + countLabel(static_cast<std::size_t>(result.appliedCount), "patch", "patches") +
               (result.skippedCount > 0
                    ? ", skipped " + std::to_string(result.skippedCount)
                    : std::string()));
    }
    tui.footer(true);
    tui.pause();
    return 0;
}

}
