#include "aerofleet/io/fleet_loader.h"

#include <future>

#include <spdlog/fmt/fmt.h>

#include "aerofleet/core/errors.h"
#include "aerofleet/io/csv_reader.h"
#include "aerofleet/logging/logging.h"
#include "aerofleet/utils/scope_timer.h"
#include "aerofleet/utils/string_utils.h"

namespace aerofleet {

namespace {

/// Mandatory numeric cell. `row + 1` is the 1-based data row number used in messages.
template <typename T>
T requireNumber(const CsvTable& table, std::size_t row, std::string_view column) {
    const std::string_view text = table.cell(row, column);
    if (const auto value = utils::parseNumber<T>(text)) {
        return *value;
    }
    throw DataError(fmt::format("data row {}: column '{}' is not a valid number: '{}'", row + 1,
                                column, text));
}

/// Optional numeric cell: missing/empty -> nullopt, present but invalid -> DataError.
std::optional<double> optionalNumber(const CsvTable& table, std::size_t row, std::string_view column) {
    const auto text = table.optionalCell(row, column);
    if (!text) {
        return std::nullopt;
    }
    if (const auto value = utils::parseNumber<double>(*text)) {
        return *value;
    }
    throw DataError(fmt::format("data row {}: column '{}' is not a valid number: '{}'", row + 1,
                                column, *text));
}

Position readPosition(const CsvTable& table, std::size_t row) {
    Position position{requireNumber<double>(table, row, "latitude"),
                      requireNumber<double>(table, row, "longitude"),
                      requireNumber<double>(table, row, "altitude_m")};
    if (!isValid(position)) {
        throw DataError(fmt::format("data row {}: latitude/longitude out of range", row + 1));
    }
    return position;
}

/// Applies the optional columns shared by every aircraft type.
/// [&] Takes the aircraft BY REFERENCE and mutates it in place (no pointer, can't be null).
void applyCommonOptionals(Aircraft& aircraft, const CsvTable& table, std::size_t row) {
    aircraft.setPosition(readPosition(table, row));

    if (const auto status = table.optionalCell(row, "status")) {
        const auto parsed = statusFromString(*status);
        if (!parsed) {
            throw DataError(fmt::format("data row {}: unknown status '{}'", row + 1, *status));
        }
        aircraft.setStatus(*parsed);
    }
    if (const auto fuel = optionalNumber(table, row, "fuel_l")) {
        aircraft.setFuel(*fuel);
    }
    if (const auto callsign = table.optionalCell(row, "callsign")) {
        aircraft.setCallsign(std::string{*callsign});
    }
}

}  // namespace

std::vector<std::unique_ptr<Airplane>> loadAirplanes(const std::filesystem::path& csvPath) {
    const utils::ScopeTimer timer{"loadAirplanes"};
    const CsvTable table = readCsv(csvPath);

    std::vector<std::unique_ptr<Airplane>> airplanes;
    airplanes.reserve(table.rowCount());

    for (std::size_t row = 0; row < table.rowCount(); ++row) {
        std::string id{table.cell(row, "id")};
        std::string name{table.cell(row, "name")};
        std::string manufacturer{table.cell(row, "manufacturer")};
        const auto fuelCapacity = requireNumber<double>(table, row, "fuel_capacity_l");
        const auto fuelBurn = requireNumber<double>(table, row, "fuel_burn_lph");
        const auto wingspan = requireNumber<double>(table, row, "wingspan_m");
        const auto maxMach = requireNumber<double>(table, row, "max_mach");

        std::unique_ptr<Airplane> airplane;
        if (table.cell(row, "role") == "fighter") {
            const int stations = utils::parseNumber<int>(table.optionalCell(row, "weapon_stations").value_or("0"))
                                     .value_or(0);
            airplane = std::make_unique<FighterJet>(std::move(id), std::move(name), std::move(manufacturer),
                                                    fuelCapacity, fuelBurn, wingspan, maxMach, stations);
        } else {
            const auto payload = requireNumber<double>(table, row, "payload_kg");
            airplane = std::make_unique<Airplane>(std::move(id), std::move(name), std::move(manufacturer),
                                                  fuelCapacity, fuelBurn, wingspan, maxMach, payload);
        }
        applyCommonOptionals(*airplane, table, row);  // *ptr -> reference
        airplanes.push_back(std::move(airplane));     // unique_ptr is move-only
    }
    logging::get().info("Loaded {} airplane(s) from {}", airplanes.size(), csvPath.string());
    return airplanes;
}

std::vector<std::unique_ptr<Helicopter>> loadHelicopters(const std::filesystem::path& csvPath) {
    const utils::ScopeTimer timer{"loadHelicopters"};
    const CsvTable table = readCsv(csvPath);

    std::vector<std::unique_ptr<Helicopter>> helicopters;
    helicopters.reserve(table.rowCount());

    for (std::size_t row = 0; row < table.rowCount(); ++row) {
        const std::string_view navalText = table.cell(row, "naval");
        const bool naval = utils::iequals(navalText, "true") || navalText == "1";

        auto helicopter = std::make_unique<Helicopter>(
            std::string{table.cell(row, "id")}, std::string{table.cell(row, "name")},
            std::string{table.cell(row, "manufacturer")}, requireNumber<double>(table, row, "fuel_capacity_l"),
            requireNumber<double>(table, row, "fuel_burn_lph"), requireNumber<double>(table, row, "rotor_diameter_m"),
            requireNumber<double>(table, row, "max_speed_kmh"), requireNumber<double>(table, row, "payload_kg"), naval);
        applyCommonOptionals(*helicopter, table, row);
        helicopters.push_back(std::move(helicopter));
    }
    logging::get().info("Loaded {} helicopter(s) from {}", helicopters.size(), csvPath.string());
    return helicopters;
}

Fleet loadFleet(const std::filesystem::path& planesCsv, const std::filesystem::path& helicoptersCsv) {
    const utils::ScopeTimer timer{"loadFleet"};

    // Two independent files -> read them in parallel. Lambdas capture the paths by reference,
    // which is safe because we wait for both futures before returning.
    auto planesFuture = std::async(std::launch::async, [&planesCsv] { return loadAirplanes(planesCsv); });
    auto helicoptersFuture =
        std::async(std::launch::async, [&helicoptersCsv] { return loadHelicopters(helicoptersCsv); });

    Fleet fleet;
    auto airplanes = planesFuture.get();  // rethrows exceptions from the worker thread
    for (auto& airplane : airplanes) {
        fleet.add(std::move(airplane));  // unique_ptr<Airplane> -> unique_ptr<Aircraft> (upcast)
    }
    auto helicopters = helicoptersFuture.get();
    for (auto& helicopter : helicopters) {
        fleet.add(std::move(helicopter));
    }
    return fleet;  // Fleet is move-only: returned by (guaranteed/implicit) move, no copy
}

}  // namespace aerofleet
