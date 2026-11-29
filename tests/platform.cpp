// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#include "platform.hpp"
#include "portable_state.hpp"
#include <fstream>
#include <iostream>
#include <thread>

int main() {
    using namespace modelhub;
    const auto root = fs::temp_directory_path() / ("cymodelhub-portable-" + std::to_string(process_id()));
    fs::create_directories(root / "copy" / "_cyinstall");
    const auto copy = root / "copy";
    int failures = 0;
    const auto check = [&](bool good, const char* message) {
        if (!good) { ++failures; std::cerr << message << '\n'; }
    };
    const auto write = [](const fs::path& path, const Json& json) { std::ofstream(path) << json; };
    check(!portable_data_path(copy), "ordinary installation has no portable data");
    write(copy / "_cyinstall/portable.json", {{"portable_format", 1}, {"app_id", "another.application"}});
    check(!portable_data_path(copy), "an embedded client ignores its host application's portable marker");
    write(copy / "_cyinstall/portable.json", {{"portable_format", 1}, {"app_id", "com.cyberalien.cymodelhub"}});
    Json receipt = {{"app_id", "com.cyberalien.cymodelhub"}, {"portable", true},
                    {"install_dir", "."}, {"paths", {{"data", "UserData/data"}}}};
    write(copy / "_cyinstall/app-install.json", receipt);
    check(portable_data_path(copy) == fs::weakly_canonical(copy / "UserData/data"), "copy-local data path");
    fs::rename(copy, root / "moved");
    const auto moved = root / "moved";
    check(portable_data_path(moved) == fs::weakly_canonical(moved / "UserData/data"), "moved copy remains local");
    const auto rejected = [&] {
        try { portable_data_path(moved); return false; }
        catch (const Failure& failure) { return failure.code == "InvalidPortable"; }
    };
    receipt["paths"]["data"] = "../outside";
    write(moved / "_cyinstall/app-install.json", receipt);
    check(rejected(), "parent traversal refused");
    receipt["paths"]["data"] = to_utf8(root / "outside");
    write(moved / "_cyinstall/app-install.json", receipt);
    check(rejected(), "absolute data path refused");
    receipt["paths"]["data"] = "UserData/data";
    receipt["app_id"] = "different.app";
    write(moved / "_cyinstall/app-install.json", receipt);
    check(rejected(), "foreign receipt refused");
    receipt["app_id"] = "com.cyberalien.cymodelhub";
    write(moved / "_cyinstall/app-install.json", receipt);
    fs::create_directories(root / "outside");
    std::error_code error;
    fs::create_directory_symlink(root / "outside", moved / "UserData", error);
    if (!error) check(rejected(), "symlink escape refused");
#ifndef _WIN32
    ChildProcessGroup child;
    check(child.start("/bin/sh", {"-c", "sleep 0.1; exit 7"}), "background child starts");
    std::optional<int> result;
    for (int i = 0; i < 200 && !result; ++i) {
        result = child.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    check(result && *result == 7, "background child retains exit status");
#endif
    const auto before = root / "old-data", after = root / "new-data";
    Json state = {{"models", {{{"path", to_utf8(before / "models/model.gguf")}, {"id", "stable"},
                               {"notes", "keep"}, {"validation", {{"root", to_utf8(before / "models")}}}}}},
                  {"external", {{"path", to_utf8(root / "external/model.gguf")}}},
                  {"neighbor", {{"path", to_utf8(root / "old-data-other/model.gguf")}}},
                  {"contract", {{"path", "model.gguf"}}}, {"identity", {{"path", to_utf8(before / "source")}}}, {"idempotencyKey", to_utf8(before / "identity")}};
    rebase_portable_paths(state, before, after);
    check(state["models"][0]["path"] == to_utf8((after / "models/model.gguf").lexically_normal()), "portable model path follows its data");
    check(state["models"][0]["id"] == "stable" && state["models"][0]["notes"] == "keep", "model identity and annotations survive");
    check(state["models"][0]["validation"]["root"] == to_utf8(after / "models"), "validation root follows its data");
    check(state["external"]["path"] == to_utf8(root / "external/model.gguf") &&
          state["neighbor"]["path"] == to_utf8(root / "old-data-other/model.gguf"), "external paths are retained");
    check(state["identity"]["path"] == to_utf8(before / "source"), "artifact identities remain stable");
    check(state["contract"]["path"] == "model.gguf" && state["idempotencyKey"] == to_utf8(before / "identity"),
          "relative contracts and request identities are retained");
    fs::remove_all(root);
    return failures ? 1 : 0;
}
