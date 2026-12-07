#include "aerofleet/net/fleet_server.h"

#include <httplib.h>

#include <mutex>
#include <shared_mutex>
#include <thread>
#include <utility>

#include <spdlog/fmt/fmt.h>

#include "aerofleet/core/errors.h"
#include "aerofleet/domain/mission_planner.h"
#include "aerofleet/logging/logging.h"
#include "aerofleet/net/json.h"
#include "aerofleet/utils/string_utils.h"

namespace aerofleet {

namespace detail {

struct ServerState {
    ServerState(Fleet& fleetRef, std::string hostName, int portNumber)
        : fleet{fleetRef}, planner{fleetRef}, host{std::move(hostName)}, port{portNumber} {}

    Fleet& fleet;
    MissionPlanner planner;
    std::shared_mutex mutex;  // protects `fleet` (and the aircraft inside)
    httplib::Server server;
    std::thread worker;
    std::string host;
    int port;
};

}  // namespace detail

namespace {

using detail::ServerState;
constexpr const char* kJson = "application/json";

void reply(httplib::Response& res, int status, std::string body) {
    res.status = status;
    res.set_content(std::move(body), kJson);
}

/// Reads a numeric query parameter. `nullopt` if absent or malformed.
std::optional<double> numberParam(const httplib::Request& req, const char* name) {
    if (!req.has_param(name)) {
        return std::nullopt;
    }
    return utils::parseNumber<double>(req.get_param_value(name));
}

void registerRoutes(ServerState& state) {
    httplib::Server& server = state.server;

    server.Get("/health", [&state](const httplib::Request&, httplib::Response& res) {
        const std::shared_lock lock{state.mutex};  // shared (read) lock; CTAD deduces the mutex type
        reply(res, 200, fmt::format(R"({{"status":"UP","aircraft":{}}})", state.fleet.size()));
    });

    server.Get("/stats", [&state](const httplib::Request&, httplib::Response& res) {
        const std::shared_lock lock{state.mutex};
        reply(res, 200, net::toJson(state.fleet.stats()));
    });

    server.Get("/aircraft", [&state](const httplib::Request&, httplib::Response& res) {
        const std::shared_lock lock{state.mutex};
        std::string body = "[";
        bool first = true;
        // std::as_const picks the read-only forEach overload (we only hold a shared lock).
        std::as_const(state.fleet).forEach([&](const Aircraft& aircraft) {
            if (!first) {
                body += ',';
            }
            first = false;
            body += net::toJson(aircraft);
        });
        body += ']';
        reply(res, 200, std::move(body));
    });

    server.Get("/aircraft/:id", [&state](const httplib::Request& req, httplib::Response& res) {
        const std::shared_lock lock{state.mutex};
        const Aircraft* aircraft = std::as_const(state.fleet).find(req.path_params.at("id"));
        if (aircraft == nullptr) {  // raw pointer: always check for null
            reply(res, 404, net::errorJson("unknown aircraft"));
            return;
        }
        reply(res, 200, net::toJson(*aircraft));
    });

    server.Post("/aircraft/:id/refuel", [&state](const httplib::Request& req, httplib::Response& res) {
        const auto liters = numberParam(req, "liters");
        if (!liters || *liters <= 0.0) {
            reply(res, 400, net::errorJson("query parameter 'liters' must be a positive number"));
            return;
        }
        const std::unique_lock lock{state.mutex};  // exclusive (write) lock
        Aircraft* aircraft = state.fleet.find(req.path_params.at("id"));
        if (aircraft == nullptr) {
            reply(res, 404, net::errorJson("unknown aircraft"));
            return;
        }
        const double added = aircraft->refuel(*liters);
        reply(res, 200, fmt::format(R"({{"id":"{}","addedL":{:.1f},"fuelL":{:.1f}}})",
                                    net::jsonEscape(aircraft->id()), added, aircraft->fuelL()));
    });

    server.Post("/aircraft/:id/complete", [&state](const httplib::Request& req, httplib::Response& res) {
        const std::unique_lock lock{state.mutex};
        Aircraft* aircraft = state.fleet.find(req.path_params.at("id"));
        if (aircraft == nullptr) {
            reply(res, 404, net::errorJson("unknown aircraft"));
            return;
        }
        aircraft->completeMission();
        reply(res, 200, net::toJson(*aircraft));
    });

    server.Post("/missions/patrol", [&state](const httplib::Request& req, httplib::Response& res) {
        const double hours = numberParam(req, "hours").value_or(2.0);
        std::string area = req.has_param("area") ? req.get_param_value("area") : "UNSPECIFIED";

        const std::unique_lock lock{state.mutex};
        const auto assignment = state.planner.assign(Mission{PatrolMission{std::move(area), hours}});
        if (!assignment) {
            reply(res, 409, net::errorJson("no suitable aircraft available"));
            return;
        }
        reply(res, 200, net::toJson(*assignment));
    });

    server.Post("/missions/transport", [&state](const httplib::Request& req, httplib::Response& res) {
        const auto cargo = numberParam(req, "cargo_kg");
        const auto lat = numberParam(req, "lat");
        const auto lon = numberParam(req, "lon");
        if (!cargo || !lat || !lon) {
            reply(res, 400, net::errorJson("parameters 'cargo_kg', 'lat' and 'lon' are required numbers"));
            return;
        }
        const Position destination{*lat, *lon, 0.0};
        if (!isValid(destination)) {
            reply(res, 400, net::errorJson("lat/lon out of range"));
            return;
        }
        const std::unique_lock lock{state.mutex};
        const auto assignment = state.planner.assign(Mission{TransportMission{*cargo, destination}});
        if (!assignment) {
            reply(res, 409, net::errorJson("no suitable aircraft available"));
            return;
        }
        reply(res, 200, net::toJson(*assignment));
    });

    // Last-resort handler: turns any exception thrown by a route into a JSON 500.
    server.set_exception_handler([](const httplib::Request&, httplib::Response& res, std::exception_ptr ep) {
        std::string message = "internal error";
        try {
            std::rethrow_exception(std::move(ep));
        } catch (const std::exception& e) {
            message = e.what();
        } catch (...) {
        }
        logging::get().error("HTTP handler failed: {}", message);
        reply(res, 500, net::errorJson(message));
    });

    server.set_logger([](const httplib::Request& req, const httplib::Response& res) {
        logging::get().debug("{} {} -> {}", req.method, req.path, res.status);
    });
}

}  // namespace

FleetServer::FleetServer(Fleet& fleet, std::string host, int port)
    : state_{std::make_unique<detail::ServerState>(fleet, std::move(host), port)} {
    registerRoutes(*state_);
}

FleetServer::~FleetServer() {
    stop();
}

void FleetServer::start() {
    auto& s = *state_;
    if (s.worker.joinable()) {
        return;  // already running
    }
    if (s.port == 0) {
        s.port = s.server.bind_to_any_port(s.host);
        if (s.port < 0) {
            throw AeroFleetError(fmt::format("Cannot bind HTTP server on {}:any", s.host));
        }
    } else if (!s.server.bind_to_port(s.host, s.port)) {
        throw AeroFleetError(fmt::format("Cannot bind HTTP server on {}:{}", s.host, s.port));
    }
    s.worker = std::thread{[&s] { s.server.listen_after_bind(); }};
    s.server.wait_until_ready();
    logging::get().info("HTTP API listening on http://{}:{}", s.host, s.port);
}

void FleetServer::stop() {
    auto& s = *state_;
    if (s.server.is_running()) {
        s.server.stop();
    }
    if (s.worker.joinable()) {
        s.worker.join();
        logging::get().info("HTTP API stopped");
    }
}

int FleetServer::port() const noexcept {
    return state_->port;
}

}  // namespace aerofleet
