// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#include "mcp_gateway.hpp"
#include <cymcp/insight.hpp>

namespace modelhub {
namespace {
constexpr std::size_t document_limit = 4 * 1024 * 1024;
#ifdef CYMCP_HAS_CODE_MODE
constexpr bool default_code_mode = true;
#else
constexpr bool default_code_mode = false;
#endif

void add_document(cymcp::ResourceRegistry& resources, const cymcp::DocumentationLink& link,
                  const fs::path& path) {
    // Stat metadata only at startup; capture an immutable bounded snapshot on the first read.
    std::error_code error;
    const auto size = fs::file_size(path, error);
    if (error || size > document_limit)
        throw cymcp::Error("InvalidOptions", "Documentation resource is missing or exceeds 4 MiB");
    struct Snapshot {
        std::mutex mutex;
        std::optional<std::string> bytes;
    };
    auto snapshot = std::make_shared<Snapshot>();
    cymcp::Resource resource;
    resource.uri = link.uri;
    resource.name = link.title;
    resource.description = link.description;
    resource.mime_type = link.mime_type.empty() ? "text/plain" : link.mime_type;
    resource.size = static_cast<std::size_t>(size);
    resource.read = [snapshot, path, size](std::size_t offset, std::size_t length,
                                           const cymcp::CallContext& context) {
        context.cancellation.check();
        std::lock_guard lock(snapshot->mutex);
        if (!snapshot->bytes) {
            auto bytes = read_file(path, document_limit);
            if (!bytes || bytes->size() != size)
                throw cymcp::Error("ResourceUnavailable",
                                   "Documentation changed or is unavailable; restart the server");
            snapshot->bytes = std::move(bytes);
        }
        context.cancellation.check();
        return offset < snapshot->bytes->size() ? snapshot->bytes->substr(offset, length) : std::string();
    };
    resources.add(std::move(resource));
}
} // namespace

std::string mcp_operation_name(std::string name) {
    if (const auto split = name.find('_'); split != std::string::npos) name[split] = '.';
    return name;
}

McpGateway::McpGateway(std::shared_ptr<const cymcp::Registry> source, const fs::path& data,
                       cymcp::Policy policy) {
    CYMCP_INSIGHT_SCOPE("CyModelHub/McpGateway/Configure");
    cymcp::ToolGatewayOptions options;
    resources_ = std::make_shared<cymcp::ResourceRegistry>(std::move(policy), options.resources);
    Json config = Json::object();
    const auto config_path = data / "mcp-gateway.json";
    if (fs::exists(config_path)) {
        const auto bytes = read_file(config_path, 1024 * 1024);
        if (!bytes) throw cymcp::Error("InvalidOptions", "Cannot read MCP gateway configuration");
        config = Json::parse(*bytes, nullptr, false);
        if (!config.is_object())
            throw cymcp::Error("InvalidOptions", "MCP gateway configuration must be an object");
    }
    const auto documentation = config.value("documentation", Json::object());
    if (documentation.value("enabled", true)) {
        if (documentation.contains("entries")) {
            const auto& entries = documentation.at("entries");
            if (!entries.is_array() || entries.empty() || entries.size() > 1024)
                throw cymcp::Error("InvalidOptions", "Documentation entries must contain 1 to 1024 links");
            for (const auto& entry : entries) {
                cymcp::DocumentationLink link;
                link.id = entry.at("id");
                link.title = entry.at("title");
                link.uri = entry.at("uri");
                link.kind = entry.value("kind", "app");
                link.format = entry.value("format", "link");
                link.mime_type = entry.value("mimeType", "");
                link.description = entry.value("description", "");
                link.language = entry.value("language", "");
                link.version = entry.value("version", "");
                // Only an explicit host configuration maps a URI to a file. No network fetching.
                if (entry.contains("resourcePath"))
                    add_document(*resources_, link,
                                 config_path.parent_path() /
                                     from_utf8(entry.at("resourcePath").get<std::string>()));
                options.documentation.push_back(std::move(link));
            }
        } else {
            const auto base = executable_path().parent_path();
            const auto add = [&](const char* id, const char* title, const char* kind, const fs::path& path) {
                cymcp::DocumentationLink link;
                link.id = id;
                link.title = title;
                link.kind = kind;
                link.uri = "cymodelhub://documentation/" + link.id;
                link.format = "markdown";
                link.mime_type = "text/markdown";
                link.language = "en";
                link.version = CYMODELHUB_VERSION;
                add_document(*resources_, link, path);
                options.documentation.push_back(std::move(link));
            };
            add("ai", "CyModelHub AI guide", "ai", base / "docs/AI.md");
            add("integration", "CyModelHub application integration", "app", base / "docs/INTEGRATION.md");
            add("api", "CyModelHub complete operation reference", "app", base / "docs/API.md");
            cymcp::DocumentationLink manual;
            manual.id = "manual";
            manual.title = "CyModelHub complete CyDoc manual";
            manual.uri = local_file_url(base / "Documentation/Documentation.html") + "#/en/overview";
            manual.format = "cydoc";
            manual.mime_type = "text/html";
            manual.language = "en";
            options.documentation.push_back(std::move(manual));
        }
    }
    if (config.value("codeMode", default_code_mode)) {
#ifdef CYMCP_HAS_CODE_MODE
        cymcp::CodeModeOptions code_options;
        code_options.gateway = std::move(options);
        code_ =
            std::make_unique<cymcp::CodeModeGateway>(std::move(source), std::move(code_options), resources_);
        tools_ = code_->tools();
#else
        throw cymcp::Error("Unsupported", "Code Mode requires a build with CYMODELHUB_CODE_MODE=ON");
#endif
    } else {
        gateway_ = std::make_unique<cymcp::ToolGateway>(std::move(source), std::move(options), resources_);
        tools_ = gateway_->tools();
    }
}
} // namespace modelhub
