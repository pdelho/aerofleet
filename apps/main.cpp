#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <spdlog/fmt/fmt.h>

#include "aerofleet/config/config.h"
#include "aerofleet/core/errors.h"
#include "aerofleet/domain/mission_planner.h"
#include "aerofleet/examples/pointers_and_references.h"
#include "aerofleet/io/fleet_loader.h"
#include "aerofleet/logging/logging.h"
#include "aerofleet/net/fleet_server.h"

namespace {

volatile std::sig_atomic_t g_stopRequested = 0;

// [[maybe_unused]] documents that the parameter is intentionally ignored (no compiler warning).
extern "C" void onSignal([[maybe_unused]] int signalNumber) {
    g_stopRequested = 1;  // only async-signal-safe work allowed in a signal handler
}

struct Options {
    std::string configPath{"config/app.properties"};
    bool serve{false};
    bool tour{false};
    bool help{false};
};

Options parseArguments(int argc, char** argv) {
    Options options;
    const std::vector<std::string_view> args(argv + 1, argv + argc);
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--config" && i + 1 < args.size()) {
            options.configPath = std::string{args[++i]};
        } else if (args[i] == "--serve") {
            options.serve = true;
        } else if (args[i] == "--tour") {
            options.tour = true;
        } else if (args[i] == "--help" || args[i] == "-h") {
            options.help = true;
        } else {
            throw aerofleet::AeroFleetError(fmt::format("Unknown argument '{}' (try --help)", args[i]));
        }
    }
    return options;
}

void printUsage() {
    std::cout << "aerofleet_app [--config <file>] [--serve] [--tour] [--help]\n"
                 "  --config <file>  properties file (default: config/app.properties)\n"
                 "  --serve          start the HTTP API and wait for Ctrl+C\n"
                 "  --tour           run the pointer/reference guided tour\n";
}

void printFleet(const aerofleet::Fleet& fleet) {
    auto& log = aerofleet::logging::get();
    log.info("Fleet ({} aircraft):", fleet.size());
    fleet.forEach([&log](const aerofleet::Aircraft& aircraft) { log.info("  {}", aircraft.describe()); });
    const auto stats = fleet.stats();
    log.info("Stats: {} airplanes, {} helicopters, avg fuel {:.0f} %, fastest = {}", stats.airplanes,
             stats.helicopters, stats.averageFuelRatio * 100.0, stats.fastest.value_or("n/a"));
}

void runDemoMissions(aerofleet::Fleet& fleet) {
    using namespace aerofleet;
    auto& log = logging::get();
    MissionPlanner planner{fleet};

    const std::vector<Mission> missions{
        PatrolMission{"STRAIT-OF-GIBRALTAR", 3.0},
        TransportMission{20000.0, Position{36.6450, -6.3494, 0.0}},  // heavy cargo to Rota
        RescueMission{8, Position{36.7213, -4.4214, 0.0}},           // rescue near Malaga
        TransportMission{500000.0, Position{36.6450, -6.3494, 0.0}}  // impossible payload
    };
    for (const Mission& mission : missions) {
        log.info("Planning: {}", describe(mission));
        if (const auto assignment = planner.assign(mission)) {
            log.info("  -> assigned to {} ({:.0f} km to target)", assignment->aircraftId,
                     assignment->distanceToTargetKm);
        } else {
            log.warn("  -> nobody can do it");
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    using namespace aerofleet;
    try {
        const Options options = parseArguments(argc, argv);
        if (options.help) {
            printUsage();
            return 0;
        }

        const Config config = Config::fromFile(options.configPath);
        logging::init(config);
        auto& log = logging::get();
        log.info("AeroFleet starting (config: {})", options.configPath);

        Fleet fleet = loadFleet(config.getString("data.planes", "data/planes.csv"),
                                config.getString("data.helicopters", "data/helicopters.csv"));
        printFleet(fleet);

        if (options.tour) {
            examples::runPointerReferenceTour(fleet);
        } else if (!options.serve) {
            runDemoMissions(fleet);
        }

        if (options.serve) {
            std::signal(SIGINT, onSignal);
            std::signal(SIGTERM, onSignal);

            FleetServer server{fleet, config.getString("server.host", "127.0.0.1"),
                               config.getInt("server.port", 8080)};
            server.start();
            while (g_stopRequested == 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds{200});
            }
            log.info("Shutdown requested");
            server.stop();
        }

        logging::shutdown();
        return 0;
    } catch (const AeroFleetError& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "Unexpected error: " << error.what() << '\n';
        return 2;
    }
}
