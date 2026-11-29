// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "platform.hpp"
#include <algorithm>

namespace modelhub {
// Rebase only filesystem fields inside this copy's data. External models and
// request identities remain unchanged, and the on-disk model schema stays compatible.
inline void rebase_portable_paths(Json& value, const fs::path& previous, const fs::path& current) {
    if (value.is_array()) {
        for (auto& item : value) rebase_portable_paths(item, previous, current);
    } else if (value.is_object()) {
        for (auto& [key, item] : value.items()) {
            if (key == "identity") continue; // Artifact identities must keep their original hash.
            if (!item.is_string()) { rebase_portable_paths(item, previous, current); continue; }
            if (key != "path" && key != "root" && key != "entry" && key != "target" &&
                key != "destination" && key != "dataDirectory" && key != "managedStore") continue;
            const auto path = from_utf8(item.get<std::string>()).lexically_normal();
            if (!path.is_absolute()) continue;
            const auto relative = path.lexically_relative(previous);
            if (relative.empty() || relative.has_root_path()) continue;
            if (std::any_of(relative.begin(), relative.end(), [](const auto& part) { return part == ".."; })) continue;
            item = to_utf8((current / relative).lexically_normal());
        }
    }
}

inline std::optional<fs::path> portable_state_directory(const fs::path& file) {
    const auto directory = portable_data_path(executable_path().parent_path());
    if (!directory) return {};
    std::error_code error;
    if (fs::weakly_canonical(file.parent_path(), error) != *directory || error) return {};
    return directory;
}

inline Json read_portable_state(const fs::path& file) {
    const auto contents = read_file(file);
    auto value = contents ? Json::parse(*contents, nullptr, false) : Json();
    if (!value.is_object()) return value;
    const auto directory = portable_state_directory(file);
    const auto previous = value.find("portableDataDirectory");
    if (directory && previous != value.end() && previous->is_string()) {
        const auto old = from_utf8(previous->get<std::string>()).lexically_normal();
        if (old.is_absolute() && old != old.root_path() && old != *directory)
            rebase_portable_paths(value, old, *directory);
    }
    return value;
}

inline Json portable_state_document(Json value, const fs::path& file) {
    if (const auto directory = portable_state_directory(file))
        value["portableDataDirectory"] = to_utf8(*directory);
    return value;
}
} // namespace modelhub
