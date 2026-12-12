#include "core.hpp"
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace ad;
namespace {
struct Server {
    SOCKET listener = INVALID_SOCKET;
    std::thread thread;
    std::string received;
    uint16_t port = 0;
    explicit Server(std::string response) : Server(std::vector<std::string>{std::move(response)}) {}
    explicit Server(std::vector<std::string> responses) {
        listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (listener == INVALID_SOCKET)
            throw std::runtime_error("test socket failed");
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (bind(listener, (sockaddr *)&addr, sizeof addr) || listen(listener, 1))
            throw std::runtime_error("test bind failed");
        int len = sizeof addr;
        getsockname(listener, (sockaddr *)&addr, &len);
        port = ntohs(addr.sin_port);
        thread = std::thread([this, responses = std::move(responses)] {
            for (const auto &response : responses) {
                fd_set ready;
                FD_ZERO(&ready);
                FD_SET(listener, &ready);
                timeval timeoutAccept{5, 0};
                if (select(0, &ready, nullptr, nullptr, &timeoutAccept) <= 0)
                    return;
                auto client = accept(listener, nullptr, nullptr);
                if (client == INVALID_SOCKET)
                    return;
                DWORD timeout = 5000;
                setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof timeout);
                char buffer[4096];
                int n;
                std::string request;
                while ((n = recv(client, buffer, sizeof buffer, 0)) > 0) {
                    request.append(buffer, n);
                    auto split = request.find("\r\n\r\n");
                    if (split != std::string::npos) {
                        auto length = request.find("Content-Length: ");
                        size_t count =
                            length == std::string::npos ? 0 : std::stoull(request.substr(length + 16));
                        if (request.size() >= split + 4 + count)
                            break;
                    }
                }
                received += request;
                size_t sent = 0;
                while (sent < response.size()) {
                    int n = send(client, response.data() + sent, (int)(response.size() - sent), 0);
                    if (n <= 0)
                        break;
                    sent += n;
                }
                shutdown(client, SD_BOTH);
                closesocket(client);
            }
        });
    }
    void join() {
        if (thread.joinable())
            thread.join();
    }
    ~Server() {
        closesocket(listener);
        join();
    }
    std::string base() {
        return "http://127.0.0.1:" + std::to_string(port) + "/v1";
    }
};
std::string reply(const J &value, int status = 200) {
    auto body = value.dump();
    return "HTTP/1.1 " + std::to_string(status) +
           " Test\r\nContent-Type: application/json\r\nContent-Length: " + std::to_string(body.size()) +
           "\r\nConnection: close\r\n\r\n" + body;
}
} // namespace
int network_tests(Models &models) {
    WSADATA ws{};
    if (WSAStartup(MAKEWORD(2, 2), &ws))
        throw std::runtime_error("Winsock init failed");
    int count = 0;
    auto check = [&](bool result, const char *label) {
        if (!result)
            throw std::runtime_error(label);
        ++count;
    };
    J p = {{"model", "mock"}, {"protocol", "chat"}, {"auth", "api-key"}};
    {
        Server server(reply({{"choices", J::array({{{"message", {{"content", "OK"}}}}})}}));
        p["base_url"] = server.base();
        auto result =
            models.request(p, "fake-network-key", "chat/completions", Models::payload(p, "s", "p", 128));
        server.join();
        check(server.received.find("POST /v1/chat/completions") != std::string::npos, "network request path");
        check(server.received.find("api-key: fake-network-key") != std::string::npos &&
                  server.received.find("Authorization:") == std::string::npos,
              "Azure header");
        check(Models::extract(result, "chat") == "OK", "network response extraction");
    }
    {
        Server server("HTTP/1.1 302 Found\r\nLocation: http://127.0.0.1:1/leak\r\nContent-Length: "
                      "0\r\nConnection: close\r\n\r\n");
        p["base_url"] = server.base();
        bool refused = false;
        try {
            models.request(p, "secret", "models");
        } catch (const std::exception &) {
            refused = true;
        }
        check(refused, "redirect must be refused");
    }
    {
        Server server(reply({{"error", "fake-network-key must not appear"}}, 401));
        p["base_url"] = server.base();
        bool refused = false;
        try {
            models.request(p, "fake-network-key", "models");
        } catch (const std::exception &e) {
            refused = true;
            check(std::string(e.what()).find("fake-network-key") == std::string::npos,
                  "server credential echo");
        }
        check(refused, "HTTP error surfaced");
    }
    {
        Server server(reply({{"content", J::array({{{"type", "text"}, {"text", "OK"}}})}}));
        p["base_url"] = server.base();
        p["protocol"] = "anthropic";
        p["auth"] = "x-api-key";
        models.request(p, "fake-anthropic", "messages", Models::payload(p, "sys", "prompt", 128));
        server.join();
        check(server.received.find("x-api-key: fake-anthropic") != std::string::npos &&
                  server.received.find("anthropic-version: 2023-06-01") != std::string::npos,
              "Anthropic headers");
    }
    {
        Server server(reply({{"data", J::array({{{"id", "model-a"}}, {{"id", "model-a"}},
                                                 {{"id", nullptr}}, {{"id", "model-b"}}, "model-c"})}}));
        auto countBefore = models.list().size();
        auto rows = models.discover({{"base_url", server.base()}, {"protocol", "responses"},
                                     {"api_key", "draft-key"}});
        server.join();
        check(server.received.starts_with("GET /v1/models ") &&
                  server.received.find("Authorization: Bearer draft-key") != std::string::npos,
              "standard model discovery is an authenticated GET independent of generation protocol");
        check(rows == J::array({"model-a", "model-b", "model-c"}), "discover deduplicates valid IDs");
        check(models.list().size() == countBefore, "unsaved discovery does not create a connection");
    }
    {
        Server server(std::vector<std::string>{
            reply({{"data", J::array({{{"id", "claude-first"}}})}, {"has_more", true}, {"last_id", "page-1"}}),
            reply({{"data", J::array({{{"id", "claude-second"}}})}, {"has_more", false}, {"last_id", nullptr}})});
        auto rows = models.discover({{"base_url", server.base()}, {"protocol", "anthropic"},
                                     {"models_path", "/gateway/models"}, {"api_key", "draft-claude"}});
        server.join();
        check(rows == J::array({"claude-first", "claude-second"}) &&
                  server.received.starts_with("GET /gateway/models ") &&
                  server.received.find("GET /gateway/models?after_id=page-1 ") != std::string::npos &&
                  server.received.find("x-api-key: draft-claude") != std::string::npos,
              "Claude pagination and same-origin absolute discovery route");
    }
    {
        Server server(reply(J::array({"remote"})));
        Server differentHost(reply({{"models", J::array({"another"})}}));
        auto stored = models.save({{"base_url", server.base()}, {"name", "Existing fixture"},
                                   {"protocol", "chat"}, {"model", "manual"}, {"api_key", "saved-draft-key"},
                                   {"models_path", "catalog/models"}});
        check(models.discover(stored) == J::array({"remote"}), "raw array discovery");
        server.join();
        check(server.received.starts_with("GET /v1/catalog/models ") &&
                  server.received.find("Authorization: Bearer saved-draft-key") != std::string::npos,
              "saved key reused only for same authority");
        auto changed = stored;
        changed["base_url"] = differentHost.base();
        check(models.discover(changed) == J::array({"another"}), "models envelope accepted");
        differentHost.join();
        check(differentHost.received.find("saved-draft-key") == std::string::npos,
              "draft discovery cannot forward stored key to another authority");
        check(models.get(stored["id"]).first == stored, "discovery preserves existing connection and default");
        auto switching = stored;
        switching["models"] = J::array({"manual", "other"});
        switching["status"] = "connected";
        models.save(switching);
        models.select_default(stored["id"], "other");
        auto [selected, selectedKey] = models.get(stored["id"]);
        check(selected["model"] == "other" && selected["models"] == switching["models"] &&
                  selectedKey == "saved-draft-key" && selected["status"] == "untested" &&
                  selected["revision"] != stored["revision"],
              "quick default selection preserves the list and stored key and invalidates stale test status");
        bool unknownModel = false;
        try {
            models.select_default(stored["id"], "not-configured");
        } catch (const std::exception &) {
            unknownModel = true;
        }
        check(unknownModel && models.get(stored["id"]).first["model"] == "other",
              "quick default selection cannot add unknown model IDs");
        changed["models_path"] = "//example.com/models";
        bool rejected = false;
        try {
            models.discover(changed);
        } catch (const std::exception &) {
            rejected = true;
        }
        check(rejected, "cross-origin model-list override refused");
        models.remove(stored["id"]);
    }
    {
        std::string draft =
            "---\nname: enhanced-skill\ndescription: Review supplied records for quality problems and "
            "provide a reproducible report when the user requests validation.\n---\n\n# Workflow\n\nCheck "
            "inputs and output findings with evidence.\n";
        Server server(reply(
            {{"choices", J::array({{{"message", {{"content", draft}}}, {"finish_reason", "length"}}})}}));
        auto preset = models.save({{"name", "Generator fixture"},
                                   {"base_url", server.base()},
                                   {"protocol", "chat"},
                                   {"model", "mock"}});
        J options = {{"detail", "detailed"},
                     {"language", "en"},
                     {"tokens", "4096"},
                     {"context", "Output CSV with file and reason columns."},
                     {"existing", draft}};
        auto generated = models.generate(preset["id"], "Improve this records validation skill.", options);
        server.join();
        auto body = J::parse(server.received.substr(server.received.find("\r\n\r\n") + 4));
        auto requirements = J::parse(body["messages"][1]["content"].get<std::string>());
        check(requirements["待完善草稿"] == draft && requirements["补充背景与约束"] == options["context"],
              "generator retains existing draft and supplied constraints");
        check(body["max_tokens"] == 4096 && generated["valid"] == true,
              "generator output budget and skill parsing");
        check(generated["truncated"] == true && !generated["quality"]["suggestions"].empty(),
              "generator surfaces truncation and sparse draft");
        models.remove(preset["id"]);
    }
    WSACleanup();
    return count;
}
