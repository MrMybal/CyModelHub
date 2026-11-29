// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "platform.hpp"

#include <cymodelhub/client.hpp>
#include <thread>

namespace modelhub {
// The service checks for running jobs and refuses new ones once shutdown begins.
inline void stop_idle_service(cymodelhub::Options options = {}) {
    options.start_service = false;
    cymodelhub::Client running(options);
    if (running.available()) running.invoke("hub_shutdown", {{"whenIdle", true}});

    const auto directory = options.data_directory.empty() ? data_path() : options.data_directory;
    const auto lock = directory / "service.lock";
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (fs::exists(lock)) {
        if (FileLock stopped(lock); stopped.held()) return;
        if (std::chrono::steady_clock::now() >= deadline)
            throw cymodelhub::Error("ShutdownTimeout", "The CyModelHub service has not stopped");
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}
} // namespace modelhub
