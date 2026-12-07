#include "aerofleet/net/json.h"

#include <spdlog/fmt/fmt.h>

namespace aerofleet::net {

std::string jsonEscape(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (const char c : text) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    out += fmt::format("\\u{:04x}", static_cast<unsigned>(static_cast<unsigned char>(c)));
                } else {
                    out.push_back(c);
                }
        }
    }
    return out;
}

std::string toJson(const Aircraft& aircraft) {
    const Position& p = aircraft.position();
    std::string out = fmt::format(
        R"({{"id":"{}","name":"{}","manufacturer":"{}","type":"{}","status":"{}",)",
        jsonEscape(aircraft.id()), jsonEscape(aircraft.name()), jsonEscape(aircraft.manufacturer()),
        aircraft.type(), toString(aircraft.status()));
    out += fmt::format(R"("fuelL":{:.1f},"fuelCapacityL":{:.1f},"rangeKm":{:.1f},"maxSpeedKmh":{:.1f},)",
                       aircraft.fuelL(), aircraft.fuelCapacityL(), aircraft.rangeKm(),
                       aircraft.maxSpeedKmh());
    out += fmt::format(R"("position":{{"lat":{:.5f},"lon":{:.5f},"altM":{:.1f}}},)", p.latitudeDeg,
                       p.longitudeDeg, p.altitudeM);
    out += aircraft.callsign() ? fmt::format(R"("callsign":"{}",)", jsonEscape(*aircraft.callsign()))
                               : std::string{R"("callsign":null,)"};
    out += aircraft.mission() ? fmt::format(R"("mission":"{}"}})", missionName(*aircraft.mission()))
                              : std::string{R"("mission":null})"};
    return out;
}

std::string toJson(const FleetStats& stats) {
    return fmt::format(
        R"({{"total":{},"airplanes":{},"helicopters":{},"averageFuelRatio":{:.3f},"fastest":{}}})",
        stats.total, stats.airplanes, stats.helicopters, stats.averageFuelRatio,
        stats.fastest ? fmt::format("\"{}\"", jsonEscape(*stats.fastest)) : std::string{"null"});
}

std::string toJson(const MissionPlanner::Assignment& assignment) {
    return fmt::format(R"({{"aircraft":"{}","mission":"{}","distanceToTargetKm":{:.1f}}})",
                       jsonEscape(assignment.aircraftId), missionName(assignment.mission),
                       assignment.distanceToTargetKm);
}

std::string errorJson(std::string_view message) {
    return fmt::format(R"({{"error":"{}"}})", jsonEscape(message));
}

}  // namespace aerofleet::net
