// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#include "cyinstaller.hpp"
#include "platform.hpp"

#include <SDL3/SDL.h>
#include <sstream>
#include <utility>

namespace app {
namespace {
Json read_json(const modelhub::fs::path& file) {
    const auto contents = modelhub::read_file(file, 1024 * 1024);
    return contents ? Json::parse(*contents, nullptr, false) : Json();
}

SDL_Process* start_process(const std::string& exe, const std::vector<std::string>& args) {
    std::vector<const char*> command{exe.c_str()};
    for (const auto& argument : args) command.push_back(argument.c_str());
    command.push_back(nullptr);
    const auto properties = SDL_CreateProperties();
    if (!properties) return nullptr;
    SDL_SetPointerProperty(properties, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, command.data());
    // A Windows GUI process has no console handles for its children to inherit.
    SDL_SetNumberProperty(properties, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(properties, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(properties, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER,
                          SDL_PROCESS_STDIO_APP);
    SDL_SetBooleanProperty(properties, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);
    auto* process = SDL_CreateProcessWithProperties(properties);
    SDL_DestroyProperties(properties);
    return process;
}

void parse_event(const std::string& line, Json& result) {
    auto event = Json::parse(line, nullptr, false);
    if (event.is_object() && event.contains("type") && event["type"] == "result") result = std::move(event);
}

std::string result_message(const Json& result) {
    if (!result.is_object()) return {};
    const auto message = result.find("message");
    return message != result.end() && message->is_string() ? message->get<std::string>() : std::string();
}

int result_code(const Json& result) {
    if (!result.is_object()) return -1;
    const auto code = result.find("code");
    return code != result.end() && code->is_number_integer() ? code->get<int>() : -1;
}
} // namespace

Installer::Installer(bool enabled, const std::string& data_argument) {
    if (!enabled) return;
    const bool windows = SDL_strcmp(SDL_GetPlatform(), "Windows") == 0;
    if (!windows && SDL_strcmp(SDL_GetPlatform(), "Linux") != 0) return;
    const auto directory = modelhub::executable_path().parent_path() / "_cyinstall";
    const auto registration = read_json(directory / "app-install.json");
    const auto manifest = read_json(directory / "cyinstaller.json");
    if (!registration.is_object() || !registration.contains("app_id") ||
        registration["app_id"] != "com.cyberalien.cymodelhub" || !manifest.is_object()) return;
    std::error_code error;
    const auto cli = directory / (windows ? "cyinstall.exe" : "cyinstall");
    const auto ui = directory / (windows ? "cyinstall-ui.exe" : "cyinstall-ui");
    if (!modelhub::fs::is_regular_file(cli, error) || !modelhub::fs::is_regular_file(ui, error)) return;
    cli_ = modelhub::to_utf8(cli);
    ui_ = modelhub::to_utf8(ui);
    if (const auto update = manifest.find("update"); update != manifest.end() && update->is_object())
        confirm_startup_ = update->contains("confirm_startup") && (*update)["confirm_startup"] == true;
    if (!data_argument.empty())
        relaunch_arguments_ = modelhub::process_arguments({"--data", data_argument});
}

Installer::~Installer() {
    if (process_) SDL_DestroyProcess(process_);
}

std::vector<std::string> Installer::window_arguments(std::vector<std::string> command) const {
    command.insert(command.end(), {"--wait-pid", std::to_string(modelhub::process_id()), "--relaunch"});
    if (!relaunch_arguments_.empty()) command.insert(command.end(), {"--relaunch-args", relaunch_arguments_});
    return command;
}

bool Installer::startup() {
    if (!needs_confirmation()) return false;
    auto* process = start_process(cli_, {"--json", "--non-interactive", "startup"});
    if (!process) {
        startup_error_ = modelhub::system_text(SDL_GetError());
        return false;
    }
    std::size_t size = 0;
    auto* bytes = static_cast<char*>(SDL_ReadProcess(process, &size, nullptr));
    Json result;
    if (bytes) {
        std::istringstream stream(std::string(bytes, size));
        for (std::string line; std::getline(stream, line);) parse_event(line, result);
        SDL_free(bytes);
    }
    SDL_DestroyProcess(process);
    const int code = result_code(result);
    if (code == 103) {
        if (modelhub::spawn_detached(modelhub::from_utf8(ui_), window_arguments({"startup"}))) return true;
        startup_error_ = "Could not open the CyInstaller rollback window.";
    } else if (code != 0 || !result.is_object()) {
        startup_error_ = result_message(result);
        if (startup_error_.empty()) startup_error_ = "CyInstaller could not check startup.";
    }
    return false;
}

bool Installer::start(Action action, const std::string& value) {
    if (!managed() || busy()) return false;
    if (action == Action::window)
        return window_.start(modelhub::from_utf8(ui_), window_arguments({"--lang", value, "update", "ui"}));
    std::vector<std::string> args{"--json", "--non-interactive"};
    switch (action) {
    case Action::confirm: args.push_back("confirm"); break;
    case Action::read_channel: args.insert(args.end(), {"config", "get", "channel"}); break;
    case Action::write_channel: args.insert(args.end(), {"config", "set", "channel", value}); break;
    case Action::check: args.insert(args.end(), {"check", "--auto"}); break;
    case Action::window: break;
    }
    process_ = start_process(cli_, args);
    if (!process_) return false;
    action_ = action;
    return true;
}

void Installer::read_events() {
    auto* output = SDL_GetProcessOutput(process_);
    if (!output) return;
    char buffer[4096];
    for (std::size_t read; (read = SDL_ReadIO(output, buffer, sizeof(buffer))) != 0;) {
        line_.append(buffer, read);
        std::size_t consumed = 0;
        for (auto end = line_.find('\n'); end != std::string::npos; end = line_.find('\n', consumed)) {
            parse_event(line_.substr(consumed, end - consumed), result_);
            consumed = end + 1;
        }
        line_.erase(0, consumed);
    }
}

std::optional<Installer::Result> Installer::poll() {
    if (window_open()) {
        if (const auto code = window_.poll()) return Result{Action::window, *code, {}, {}};
        return {};
    }
    if (!process_) return {};
    read_events();
    if (!SDL_WaitProcess(process_, false, nullptr)) return {};
    read_events();
    parse_event(line_, result_);
    const int code = result_code(result_);
    SDL_DestroyProcess(process_);
    process_ = nullptr;
    line_.clear();
    auto details = std::exchange(result_, Json());
    return Result{action_, code, details, result_message(details)};
}
} // namespace app
