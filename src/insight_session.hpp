// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "platform.hpp"
#include <cymcp/insight.hpp>
#include <iostream>
#if CYMCP_INSIGHT_ENABLED
#include <CyInsightLib/CyInsight.hpp>
#endif

namespace modelhub {
// One application-owned session per process, constructed before all SDK objects/workers.
class InsightSession {
#if CYMCP_INSIGHT_ENABLED
    cyi::Session session_;
#endif
  public:
    explicit InsightSession([[maybe_unused]] const char* trace_variable) {
#if CYMCP_INSIGHT_ENABLED
        const auto file = environment(trace_variable);
        if (!file.empty()) {
            cyi::Config config;
            config.file = file;
            config.live = false;
            std::string error;
            if (!session_.Start(config, error)) std::cerr << "CyModelHub trace capture could not start\n";
        }
#endif
        CYMCP_INSIGHT_THREAD_NAME("CyModelHub/Main");
    }
    ~InsightSession() {
#if CYMCP_INSIGHT_ENABLED
        session_.Stop();
#endif
    }
    InsightSession(const InsightSession&) = delete;
    InsightSession& operator=(const InsightSession&) = delete;
};
} // namespace modelhub
