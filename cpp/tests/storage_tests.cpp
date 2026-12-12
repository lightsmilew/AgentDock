#include "core.hpp"
#include <stdexcept>
using namespace ad;
int storage_tests(const fs::path &root) {
    Store store(root / "storage-regression/data");
    auto external = root / "storage-regression/skills/sample/SKILL.md";
    const std::string content = "---\nname: storage-sample\ndescription: Repeated scans preserve data and avoid journal growth\n---\n\nRead the input and validate the result before reporting it.\n";
    atomic_write(external, content);
    auto roots = std::vector<std::pair<std::string, fs::path>>{{"Test", external.parent_path().parent_path()}};
    store.scan(roots);
    store.db.exec("PRAGMA wal_checkpoint(TRUNCATE)");
    std::atomic<bool> cancelled{false};
    auto baseline = store.measure_storage(cancelled);
    for (int i = 0; i < 40; ++i)
        if (store.scan(roots)["changed"] != 0)
            throw std::runtime_error("Unchanged scan unexpectedly reindexed content");
    auto after = store.measure_storage(cancelled);
    if (after > baseline + 8192)
        throw std::runtime_error("Repeated unchanged scans grow local storage from " + std::to_string(baseline) + " to " + std::to_string(after));
    store.setting("same-value", true);
    auto changes = sqlite3_total_changes64(store.db.db);
    store.setting("same-value", true);
    if (sqlite3_total_changes64(store.db.db) != changes)
        throw std::runtime_error("Unchanged settings write duplicate database pages");
    auto row = store.list("", "external")["items"][0];
    store.toggle(row["id"], "favorite", true);
    auto otherCase = external.parent_path().parent_path().wstring();
    std::transform(otherCase.begin(), otherCase.end(), otherCase.begin(), towupper);
    store.scan({{"Test", fs::path(otherCase)}});
    auto rows = store.list("", "external")["items"];
    if (rows.size() != 1 || rows[0]["id"] != row["id"] || rows[0]["favorite"] != 1)
        throw std::runtime_error("Path casing creates duplicate Skills or loses favorite state");
    auto baselineList = store.list("", "managed");
    auto preservedId = baselineList["items"][0]["id"].get<std::string>();
    auto oldContent = store.skill(preservedId)["content"].get<std::string>();
    auto oldHash = sha(oldContent);
    store.save({{"id", preservedId}, {"content", oldContent + "\nPreserve this extra revision.\n"}});
    store.db.run("INSERT INTO providers VALUES(?,?,?)", {"protected", "{}", "opaque-encrypted-secret"});
    store.db.run("INSERT OR IGNORE INTO blobs VALUES(?,?,?)", {"orphan-fixture", std::string(100000, 'x'), 100000});
    auto compacted = store.compact();
    if (compacted["checkpointed"] != true || !store.db.query("SELECT 1 FROM blobs WHERE hash='orphan-fixture'").empty())
        throw std::runtime_error("Database compaction fails to reclaim orphan content");
    if (store.revision(preservedId, oldHash) != oldContent ||
        store.db.query("SELECT secret FROM providers WHERE id='protected'")[0]["secret"] != "opaque-encrypted-secret")
        throw std::runtime_error("Compaction changes Skill revisions or encrypted credentials");
    if (store.db.query("PRAGMA integrity_check")[0]["integrity_check"] != "ok" || store.list("storage-sample")["total"] != 1)
        throw std::runtime_error("Compaction damages database or full text index");
    {
        DB reader(store.root / "agentdock.db");
        reader.exec("BEGIN");
        reader.query("SELECT count(*) FROM settings");
        store.setting("reader-check", 1);
        auto beforeCheckpoint = GetTickCount64();
        bool ready = store.checkpoint();
        if (ready || GetTickCount64() - beforeCheckpoint > 1000)
            throw std::runtime_error("Checkpoint blocks on concurrent external reader");
        reader.exec("COMMIT");
    }
    if (!store.checkpoint())
        throw std::runtime_error("Checkpoint does not recover when external reader completes");
    auto stableSize = store.measure_storage(cancelled);
    auto detail = store.stats()["storage_breakdown"];
    uint64_t sum = 0;
    for (auto &n : detail) sum += n.get<uint64_t>();
    if (sum != stableSize)
        throw std::runtime_error("Storage breakdown does not match total disk usage");
    return 10;
}
