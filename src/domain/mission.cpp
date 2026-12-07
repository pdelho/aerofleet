#include "aerofleet/domain/mission.h"

#include <spdlog/fmt/fmt.h>

#include "aerofleet/utils/overloaded.h"

namespace aerofleet {

using utils::overloaded;

std::string_view missionName(const Mission& mission) {
    return std::visit(overloaded{
                          [](const PatrolMission&) { return std::string_view ("PATROL"); },
                          [](const TransportMission&) -> std::string_view { return "TRANSPORT"; },
                          [](const RescueMission&) -> std::string_view { return "RESCUE"; }},
                      mission);
}

std::string describe(const Mission& mission) {
    return std::visit(
        overloaded{[](const PatrolMission& m) {
                       return fmt::format("Patrol of '{}' for {:.1f} h", m.area, m.durationH);
                   },
                   [](const TransportMission& m) {
                       return fmt::format("Transport of {:.0f} kg to ({:.4f}, {:.4f})", m.cargoKg,
                                          m.destination.latitudeDeg, m.destination.longitudeDeg);
                   },
                   [](const RescueMission& m) {
                       return fmt::format("Rescue of {} person(s) at ({:.4f}, {:.4f})", m.persons,
                                          m.location.latitudeDeg, m.location.longitudeDeg);
                   }},
        mission);
}

std::optional<Position> targetOf(const Mission& mission) {
    return std::visit(overloaded{[](const PatrolMission&) -> std::optional<Position> {
                                     return std::nullopt;
                                 },
                                 [](const TransportMission& m) -> std::optional<Position> {
                                     return m.destination;
                                 },
                                 [](const RescueMission& m) -> std::optional<Position> {
                                     return m.location;
                                 }},
                      mission);
}


std::optional<Position> targetOfV2(const Mission& mission) {
    return std::visit([](const auto& m) -> std::optional<Position> {
        using MissionType = std::decay_t<decltype(m)>;
        if constexpr (std::is_same_v<MissionType, TransportMission>) {
            return m.destination;
        } else if constexpr (std::is_same_v<MissionType, RescueMission>) {
            return m.location;
        } else {
            return std::nullopt;
        }
    }, mission);
}

}  // namespace aerofleet
