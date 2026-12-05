// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#include "fixtures.hpp"
#include "mcp_gateway.hpp"
#include "service.hpp"
#include <future>

using fixtures::check;
using modelhub::Json;
namespace {
template <class F> void rejects(F&& action, const std::string& code) {
    try {
        action();
        check(false, "expected " + code);
    } catch (const cymcp::Error& error) {
        check(error.code == code, "error " + error.code + ", expected " + code);
    }
}

void verify(const modelhub::fs::path& root, bool code_mode) {
    const auto data = root / (code_mode ? "code" : "plain");
    const auto document = data / "guide.md";
    fixtures::write(document, "old guide\n");
    Json entries = Json::array({{{"id", "guide"},
                                 {"title", "Agent guide"},
                                 {"kind", "ai"},
                                 {"format", "markdown"},
                                 {"uri", "cymodelhub://test/guide"},
                                 {"resourcePath", "guide.md"}},
                                {{"id", "manual"},
                                 {"title", "Complete manual"},
                                 {"format", "cydoc"},
                                 {"uri", "https://example.invalid/manual.html#/fr/overview"}},
                                {{"id", "pdf"},
                                 {"title", "PDF reference"},
                                 {"format", "pdf"},
                                 {"uri", "https://example.invalid/manual.pdf"}}});
    fixtures::write(
        data / "mcp-gateway.json",
        Json({{"codeMode", code_mode}, {"documentation", {{"enabled", true}, {"entries", entries}}}}).dump());

    auto hub = std::make_shared<modelhub::Hub>(data);
    auto native = modelhub::make_registry(hub);
    auto source = modelhub::make_registry(hub, true);
    cymcp::CallContext owner;
    owner.principal = "authenticated-local";
    const auto catalogue = native->describe();
    for (const auto& operation : catalogue) {
        const auto name = operation.at("name").get<std::string>();
        if (!modelhub::mcp_exposes_operation(name)) continue;
        const auto exposed = source->describe(modelhub::mcp_operation_name(name));
        check(exposed.at("inputSchema") == operation.at("inputSchema"), "preserve input schema " + name);
        check(exposed.at("description") == operation.at("description"), "preserve description " + name);
    }
    int effects = 0;
    source->add({"fixture.write",
                 "Write synthetic diagnostic lines once",
                 {{"type", "object"}, {"additionalProperties", false}},
                 Json::object(),
                 false,
                 [&](const Json&, const cymcp::CallContext&) -> Json {
                     ++effects;
                     return "start\nERROR one\nbetween\nerror two\nend\n";
                 },
                 {}});
    bool readable = true;
    modelhub::McpGateway gateway(source, data, cymcp::Policy([&](const auto&, const auto&, const auto&) {
                                     return readable ? cymcp::Decision::allow : cymcp::Decision::deny;
                                 }));
    const auto call = [&](const std::string& tool, const Json& args, const cymcp::CallContext& context) {
        return gateway.tools().invoke(tool, args, context);
    };
    check(gateway.tools().size() == (code_mode ? 6 : 5), "bounded bootstrap");
    const auto groups = call("cy_tools_search", {{"view", "categories"}}, owner);
    check(groups.at("total_functions") == source->size(), "category total covers all exposed operations");
    std::size_t sum = 0;
    for (const auto& category : groups.at("categories")) sum += category.at("functions").get<std::size_t>();
    check(sum == source->size(), "category counts");
    const auto models = call("cy_tools_search", {{"category", "models"}, {"query", "model"}}, owner);
    check(!models.at("tools").empty(), "category search");
    for (const auto& tool : models.at("tools")) {
        check(tool.at("category") == "models" && !tool.contains("inputSchema"), "metadata only");
    }
    check(call("cy_tools_describe", {{"name", "models.list"}}, owner).at("inputSchema") ==
              native->describe("models_list").at("inputSchema"),
          "load schema on demand");
    check(call("cy_tools_call", {{"name", "hub.status"}}, owner).at("name") == "CyModelHub",
          "simple service call");
    rejects([&] { call("cy_tools_call", {{"name", "models.list"}, {"arguments", {{"limit", 0}}}}, owner); },
            "InvalidParameters");
    hub->mcp_access = cymcp::LocalAccessProfile::protected_access;
    rejects([&] { call("cy_tools_call", {{"name", "scan.start"}}, owner); }, "AccessDenied");
    hub->mcp_access = cymcp::LocalAccessProfile::token_only;

    const Json grep = {{"text", "error"}, {"ignore_case", true}, {"limit", 1}, {"context_lines", 1}};
    rejects([&] { call("cy_tools_call", {{"name", "fixture.write"}, {"grep", {{"text", ""}}}}, owner); },
            "InvalidParameters");
    check(effects == 0, "validate grep before mutation");
    auto page = call("cy_tools_call", {{"name", "fixture.write"}, {"grep", grep}}, owner);
    const auto uri = page.at("resource").at("uri");
    check(page.at("matches").size() == 1 && page.at("matches")[0].at("line") == 2, "native grep first page");
    check(page.at("matches")[0].at("before").size() == 1 && page.at("matches")[0].at("after").size() == 1,
          "grep context");
    Json next = grep;
    next["uri"] = uri;
    next["cursor"] = page.at("nextCursor");
    page = call("cy_resources_grep", next, owner);
    check(page.at("matches")[0].at("line") == 4 && effects == 1, "page retained result without replay");
    cymcp::CallContext stranger;
    stranger.principal = "different-owner";
    rejects([&] { call("cy_resources_read", {{"uri", uri}}, stranger); }, "ResourceNotFound");
    readable = false;
    rejects([&] { call("cy_resources_read", {{"uri", uri}}, owner); }, "AccessDenied");
    readable = true;

    // Same-size change before first read demonstrates that startup/index search did not load it.
    fixtures::write(document, "new guide\n");
    const auto docs = call("cy_tools_search", {{"view", "documentation"}, {"kind", "ai"}}, owner);
    check(docs.at("total_documents") == 1 && docs.at("documentation")[0].at("readable") == true,
          "readable AI index");
    const auto manual = call("cy_tools_search", {{"view", "documentation"}, {"query", "cydoc"}}, owner);
    check(manual.at("documentation")[0].at("readable") == false, "link is not implicit network access");
    const auto read = call("cy_resources_read", {{"uri", "cymodelhub://test/guide"}}, owner).dump();
    check(read.find("new guide") != std::string::npos, "lazy document resource");
    fixtures::write(document, "old guide\n");
    check(call("cy_resources_read", {{"uri", "cymodelhub://test/guide"}}, owner).dump() == read,
          "immutable documentation snapshot");

    auto cancelled = owner;
    cancelled.cancellation = {};
    cancelled.cancellation.cancel();
    rejects([&] { call("cy_tools_call", {{"name", "fixture.write"}}, cancelled); }, "Cancelled");
    check(effects == 1, "cancelled call has no effect");
#ifdef CYMCP_HAS_CODE_MODE
    if (code_mode) {
        const auto result =
            call("cy_tools_execute",
                 {{"code", "const s = await tools.call('hub.status'); const m = await "
                           "tools.call('models.list', {limit:1}); return {name:s.name,total:m.total};"}},
                 owner);
        check(result.at("calls") == 2 && result.at("result").at("name") == "CyModelHub",
              "chain actual service APIs");
        hub->mcp_access = cymcp::LocalAccessProfile::protected_access;
        check(call("cy_tools_execute",
                   {{"code", "try { await tools.call('scan.start'); } catch(e) { return e.code; } return "
                             "'unexpected';"}},
                   owner)
                      .at("result") == "AccessDenied",
              "Code Mode preserves access policy");
        hub->mcp_access = cymcp::LocalAccessProfile::token_only;
        const auto filtered =
            call("cy_tools_execute",
                 {{"code", "return await tools.call('fixture.write', {}, "
                           "{grep:{text:'error',ignore_case:true,limit:1,context_lines:1}});"}},
                 owner);
        check(filtered.at("result").at("matches").size() == 1 && effects == 2, "grep before VM transfer");
        auto deadline = owner;
        deadline.cancellation = {};
        deadline.cancellation.deadline = cymcp::Clock::now() + std::chrono::milliseconds(30);
        rejects([&] { call("cy_tools_execute", {{"code", "for(;;) {}"}}, deadline); }, "Timeout");
        auto a = std::async(std::launch::async, [&] {
            return call("cy_tools_execute", {{"code", "return (await tools.call('hub.status')).name;"}},
                        owner);
        });
        auto b = std::async(std::launch::async, [&] {
            return call("cy_tools_execute",
                        {{"code", "return tools.search({view:'categories'}).total_functions;"}}, owner);
        });
        check(a.get().at("result") == "CyModelHub" && b.get().at("result") == source->size(),
              "parallel VM executions");
    }
#endif
}
} // namespace

int main() {
    const auto root = fixtures::sandbox("gateway");
    try {
        {
            auto source = std::make_shared<cymcp::Registry>(cymcp::Policy::allow_all());
            modelhub::McpGateway defaults(source, root / "defaults");
#ifdef CYMCP_HAS_CODE_MODE
            check(defaults.tools().size() == 6, "Code Mode is enabled without configuration");
            check(defaults.tools().invoke("cy_tools_execute", {{"code", "return 42;"}}).at("result") == 42,
                  "default Code Mode executes JavaScript");
#else
            check(defaults.tools().size() == 5,
                  "a build without Code Mode retains the default plain gateway");
#endif
            const auto docs = defaults.tools().invoke("cy_tools_search", {{"view", "documentation"}});
            check(docs.value("total_documents", 0) == 4, "documentation is enabled without configuration");
        }
        verify(root, false);
#ifdef CYMCP_HAS_CODE_MODE
        verify(root, true);
#else
        fixtures::write(root / "unsupported/mcp-gateway.json", R"({"codeMode":true})");
        rejects(
            [&] { modelhub::McpGateway gateway(std::make_shared<cymcp::Registry>(), root / "unsupported"); },
            "Unsupported");
#endif
    } catch (const std::exception& error) {
        check(false, std::string("unexpected error: ") + error.what());
    }
    std::error_code error;
    modelhub::fs::remove_all(root, error);
    return fixtures::failures ? 1 : 0;
}
