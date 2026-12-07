#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "aerofleet/domain/aircraft.h"

namespace aerofleet {

/// Aggregated figures for dashboards / the HTTP API.
struct FleetStats {
    std::size_t total{0};
    std::size_t airplanes{0};
    std::size_t helicopters{0};
    double averageFuelRatio{0.0};
    std::optional<AircraftId> fastest;  ///< empty when the fleet is empty
};

/// Owns a heterogeneous collection of aircraft.
///
/// Ownership model:
///  - the Fleet OWNS the aircraft through std::unique_ptr (single owner, automatic cleanup);
///  - everybody else gets NON-owning views: raw pointers (`const Aircraft*`, may be null) or
///    references (`Aircraft&`, never null). They are valid only while the aircraft stays in the fleet.
/// Because of the unique_ptrs, Fleet is move-only (copying it would need clone()).
class Fleet {
public:
    Fleet() = default;

    /// [unique_ptr by value] Ownership is TRANSFERRED to the fleet: call with std::move(ptr)
    /// or with the result of std::make_unique. Throws std::invalid_argument on null/duplicate id.
    Aircraft& add(std::unique_ptr<Aircraft> aircraft);

    [[nodiscard]] std::size_t size() const noexcept { return aircraft_.size(); }
    [[nodiscard]] bool empty() const noexcept { return aircraft_.empty(); }

    /// [raw pointer, non-owning] nullptr when the id is unknown -> the caller must check.
    /// std::string_view parameter + transparent comparator = lookup without building a std::string.
    [[nodiscard]] const Aircraft* find(std::string_view id) const noexcept;
    [[nodiscard]] Aircraft* find(std::string_view id) noexcept;

    /// [reference] Never null: throws std::out_of_range when missing.
    [[nodiscard]] Aircraft& at(std::string_view id);
    [[nodiscard]] const Aircraft& at(std::string_view id) const;

    /// Closest aircraft to `position` (any status). nullptr on an empty fleet.
    [[nodiscard]] const Aircraft* nearestTo(const Position& position) const noexcept;

    [[nodiscard]] FleetStats stats() const;

    /// Applies `fn(const Aircraft&)` to every aircraft (templates live in the header).
    template <typename Fn>
    void forEach(Fn&& fn) const {
        for (const auto& entry : aircraft_) {
            fn(*entry.second);
        }
    }

    /// Same, with mutable access: `fn(Aircraft&)`.
    template <typename Fn>
    void forEach(Fn&& fn) {
        for (auto& entry : aircraft_) {
            fn(*entry.second);
        }
    }

    /// Non-owning pointers to the aircraft satisfying `pred(const Aircraft&)`.
    template <typename Pred>
    [[nodiscard]] std::vector<const Aircraft*> filter(Pred&& pred) const {
        std::vector<const Aircraft*> result;
        for (const auto& entry : aircraft_) {
            if (pred(*entry.second)) {
                result.push_back(entry.second.get());
            }
        }
        return result;
    }

private:
    // std::less<> makes the map "transparent": find(string_view) works without a temporary string.
    std::map<AircraftId, std::unique_ptr<Aircraft>, std::less<>> aircraft_;
};

}  // namespace aerofleet
