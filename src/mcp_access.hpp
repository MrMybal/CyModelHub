// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <cymcp/http.hpp>
#include <array>

namespace modelhub {
inline constexpr std::array mcp_access_profiles{
    std::pair{"local_controlled", cymcp::LocalAccessProfile::local_controlled},
    std::pair{"free", cymcp::LocalAccessProfile::free},
    std::pair{"token_only", cymcp::LocalAccessProfile::token_only},
    std::pair{"protected", cymcp::LocalAccessProfile::protected_access},
};

// These operations belong to the authenticated application API and the CLI.
inline bool mcp_exposes_operation(std::string_view name) {
    return !name.starts_with("mcp_access_") && name != "hub_shutdown";
}
} // namespace modelhub
