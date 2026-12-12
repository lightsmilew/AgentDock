#pragma once
#include "core.hpp"

// Keep regression coverage for legacy config and uninstall helpers without
// exposing retired adapters in the catalog embedded in the shipped program.
inline void append_retired_agents(ad::Adapters &adapters) {
    auto fixture = ad::fs::path(BRAND_SOURCE_FILE).parent_path().parent_path().parent_path() /
                   "cpp/tests/fixtures/retired_agents.json";
    auto retired = ad::J::parse(ad::read(fixture));
    for (auto &entry : retired)
        adapters.catalog.push_back(entry);
}
