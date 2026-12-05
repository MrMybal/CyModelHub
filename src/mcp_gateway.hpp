// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "platform.hpp"
#include <cymcp/mcp.hpp>
#ifdef CYMCP_HAS_CODE_MODE
#include <cymcp/code_mode.hpp>
#endif

namespace modelhub {
// The MCP facade uses dotted categories; the application/client API keeps its stable names.
std::string mcp_operation_name(std::string name);

// Owns the gateway, source registry and one resource store for the entire server lifetime.
class McpGateway {
    std::unique_ptr<cymcp::ToolGateway> gateway_;
#ifdef CYMCP_HAS_CODE_MODE
    std::unique_ptr<cymcp::CodeModeGateway> code_;
#endif
    std::shared_ptr<const cymcp::Registry> tools_;
    std::shared_ptr<cymcp::ResourceRegistry> resources_;

  public:
    McpGateway(std::shared_ptr<const cymcp::Registry>, const fs::path& data,
               cymcp::Policy resource_policy = cymcp::Policy::allow_all());
    const cymcp::Registry& tools() const { return *tools_; }
    std::shared_ptr<cymcp::ResourceRegistry> resources() const { return resources_; }
};
} // namespace modelhub
