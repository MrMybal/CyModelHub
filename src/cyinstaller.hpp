// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "app_data.hpp"
#include "platform.hpp"
#include <vector>

struct SDL_Process;

namespace app {
class Installer {
  public:
    enum class Action { confirm, read_channel, write_channel, check, window };
    struct Result {
        Action action;
        int code;
        Json details;
        std::string error;
    };

    Installer(bool enabled, const std::string& data_argument);
    ~Installer();
    Installer(const Installer&) = delete;
    Installer& operator=(const Installer&) = delete;

    bool managed() const { return !cli_.empty(); }
    bool busy() const { return process_ != nullptr || window_open(); }
    bool window_open() const { return window_.started(); }
    bool needs_confirmation() const { return confirm_startup_ && startup_error_.empty(); }
    // True means the rollback window took over, before the desktop or service starts.
    bool startup();
    bool start(Action action, const std::string& value = {});
    std::optional<Result> poll();
    const std::string& startup_error() const { return startup_error_; }

  private:
    std::string cli_, ui_, relaunch_arguments_, startup_error_;
    bool confirm_startup_ = false;
    SDL_Process* process_ = nullptr;
    modelhub::ChildProcessGroup window_;
    Action action_ = Action::confirm;
    std::string line_;
    Json result_;

    std::vector<std::string> window_arguments(std::vector<std::string> command) const;
    void read_events();
};
} // namespace app
