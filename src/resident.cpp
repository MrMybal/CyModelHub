// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#include "resident.hpp"

namespace modelhub {
Resident::Resident(std::shared_ptr<Hub> hub) : hub_(std::move(hub)), registry_(make_registry(hub_)) {}

Resident::~Resident() { stop(); }

void Resident::write_descriptor(bool running) const {
    const Json descriptor = {{"name", "CyModelHub"},
                             {"version", CYMODELHUB_VERSION},
                             {"url", "http://127.0.0.1:" + std::to_string(port_)},
                             {"port", running ? port_ : 0},
                             {"pid", running ? process_id() : 0},
                             {"token", token_},
                             {"executable", to_utf8(executable_path())}};
    // Owner-only: the token gives full control of the catalogue.
    write_file_atomic(hub_->data_directory / "service.json", descriptor.dump(2), true);
}

int Resident::start(int preferred_port) {
    // The token survives restarts so MCP client configurations stay valid.
    if (const auto content = read_file(hub_->data_directory / "service.json", 65536)) {
        const auto previous = Json::parse(*content, nullptr, false);
        if (previous.is_object()) token_ = previous.value("token", std::string());
    }
    if (token_.size() < 32) token_ = cymcp::random_token();

    mcp_registry_ = make_registry(hub_, true);
    gateway_ = std::make_unique<McpGateway>(mcp_registry_, hub_->data_directory,
        cymcp::Policy([hub = hub_](const cymcp::CallContext& context, const std::string&, const Json&) {
            const auto access = cymcp::local_access_settings(hub->mcp_access.load());
            return hub->mcp_enabled && (!access.require_token || context.principal == "authenticated-local")
                ? cymcp::Decision::allow : cymcp::Decision::deny;
        }));
    cymcp::McpServerOptions mcp_options;
    mcp_options.resources = gateway_->resources();
    mcp_ = std::make_unique<cymcp::McpServer>(gateway_->tools(), "CyModelHub", mcp_options);
    const auto app_endpoint = [this](const Json& request, const cymcp::CallContext& context) {
        return cymcp::dispatch_app(*registry_, request, context);
    };
    const auto make_http = [&] {
        return std::make_unique<cymcp::LocalHttpServer>(token_, app_endpoint, 8, cymcp::provider_message_limit,
            cymcp::LocalMcpEndpoint{"CyModelHub", CYMODELHUB_VERSION,
                [this] { return cymcp::local_access_settings(hub_->mcp_access.load()).require_token; },
                [this](const Json& request, const cymcp::CallContext& context) { return mcp_->handle(request, context); },
                [this] { return hub_->mcp_enabled.load(); }});
    };
    http_ = make_http();
    if (preferred_port > 0)
        port_reservation_ = std::make_unique<FileLock>(fs::temp_directory_path() /
            ("cymodelhub-port-" + std::to_string(preferred_port) + ".lock"));
    try {
        // The usual port, unless another program (or a service for another data folder) has it.
        const bool reserved = !port_reservation_ || port_reservation_->held();
        port_ = http_->start(!reserved || loopback_port_taken(preferred_port) ? 0 : preferred_port);
    } catch (const std::exception&) {
        http_ = make_http();
        port_ = http_->start(0);
    }
    write_descriptor(true);
    return port_;
}

void Resident::stop() {
    if (!http_) return;
    mcp_->cancel_all();
    http_->stop();
    http_.reset();
    port_reservation_.reset();
    mcp_.reset();
    gateway_.reset();
    mcp_registry_.reset();
    try {
        write_descriptor(false);
    } catch (const std::exception&) {
    }
}
} // namespace modelhub
