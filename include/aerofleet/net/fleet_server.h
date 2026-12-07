#pragma once

#include <memory>
#include <string>

#include "aerofleet/domain/fleet.h"

namespace aerofleet {

namespace detail {
struct ServerState;  // defined in fleet_server.cpp (keeps the heavy httplib header out of here)
}

/// Small REST API over a Fleet (cpp-httplib), served from a background thread.
///
///   GET  /health                         liveness probe (Docker / load balancers)
///   GET  /stats                          fleet statistics
///   GET  /aircraft                       list of aircraft
///   GET  /aircraft/{id}                  one aircraft (404 if unknown)
///   POST /aircraft/{id}/refuel?liters=N  refuel
///   POST /aircraft/{id}/complete         finish the current mission
///   POST /missions/patrol?area=X&hours=N                 auto-assign the best aircraft
///   POST /missions/transport?cargo_kg=N&lat=X&lon=Y      auto-assign the best aircraft
///
/// Concurrency: HTTP handlers run on a thread pool. A std::shared_mutex lets many readers
/// (GET) run in parallel while writers (POST) get exclusive access.
///
/// [pimpl idiom] All details live behind `std::unique_ptr<detail::ServerState>`. Because
/// unique_ptr needs the COMPLETE type to destroy it, the destructor is declared here and
/// defined in the .cpp where ServerState is complete.
class FleetServer {
public:
    /// [reference] `fleet` is NOT owned: it must outlive the server. `port == 0` = any free port.
    FleetServer(Fleet& fleet, std::string host, int port);
    ~FleetServer();

    FleetServer(const FleetServer&) = delete;
    FleetServer& operator=(const FleetServer&) = delete;

    /// Binds and starts serving in a background thread. Throws AeroFleetError if binding fails.
    void start();

    /// Stops serving and joins the thread (idempotent; also called by the destructor).
    void stop();

    /// The port actually in use (useful when constructed with port 0). Valid after start().
    [[nodiscard]] int port() const noexcept;

private:
    std::unique_ptr<detail::ServerState> state_;
};

}  // namespace aerofleet
