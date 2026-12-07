#include "aerofleet/examples/pointers_and_references.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

#include "aerofleet/domain/helicopter.h"
#include "aerofleet/logging/logging.h"

namespace aerofleet::examples {

namespace {

// 1) PASS BY VALUE: the function works on a COPY; the caller's object is untouched.
void moveNorthByValue(Position position) {
    position.latitudeDeg += 1.0;
}

// 2) PASS BY (non-const) REFERENCE: alias of the caller's object, changes are visible. Can't be null.
void moveNorthByReference(Position& position) {
    position.latitudeDeg += 1.0;
}

// 3) PASS BY CONST REFERENCE: read-only, no copy. The default for "big" input parameters.
double altitudeKm(const Position& position) {
    return position.altitudeM / 1000.0;
}

// 4) PASS BY POINTER: use it when "no object" is a valid input (nullptr), or for C-style APIs.
double fuelOrZero(const Aircraft* aircraft) {
    return aircraft != nullptr ? aircraft->fuelL() : 0.0;
}

// 5) SINK PARAMETER: takes ownership of a unique_ptr (the caller must std::move it in).
void takeOwnership(Fleet& fleet, std::unique_ptr<Aircraft> aircraft) {
    fleet.add(std::move(aircraft));
}

// DANGER (kept commented on purpose): returning a reference/pointer to a local object.
//     const std::string& badName() { std::string s = "tmp"; return s; }   // dangling reference!
// The local `s` dies at the closing brace; the caller would read freed stack memory.

}  // namespace

void runPointerReferenceTour(Fleet& fleet) {
    auto& log = logging::get();
    log.info("=== Pointer & reference tour ===");

    // --- value vs reference ---------------------------------------------------------------
    Position base{40.0, -3.0, 600.0};
    moveNorthByValue(base);
    log.info("[by value]      latitude still {:.1f} (the copy was modified)", base.latitudeDeg);
    moveNorthByReference(base);
    log.info("[by reference]  latitude now   {:.1f} (original modified)", base.latitudeDeg);
    log.info("[const&]        altitude = {:.2f} km (no copy, read-only)", altitudeKm(base));

    // --- alignment --------------------------------------------------------------------------
    auto heapPosition = std::make_unique<Position>(base);  // [make_unique] over-aligned allocation OK in C++17
    const auto address = reinterpret_cast<std::uintptr_t>(heapPosition.get());
    log.info("[alignas]       sizeof(Position)={} alignof(Position)={} heap address % 32 = {}",
             sizeof(Position), alignof(Position), address % alignof(Position));

    // --- raw non-owning pointer ---------------------------------------------------------------
    const Aircraft* found = fleet.find("DOES-NOT-EXIST");
    log.info("[raw pointer]   unknown id -> {} (fuel via pointer API: {:.0f})",
             found == nullptr ? "nullptr" : "found", fuelOrZero(found));

    if (const Aircraft* first = fleet.nearestTo(base)) {
        // `first->id()` is shorthand for `(*first).id()`.
        log.info("[raw pointer]   nearest aircraft: {} / {}", first->id(), (*first).name());

        // --- pointer to member function ---------------------------------------------------------
        double (Aircraft::*getter)() const noexcept = &Aircraft::fuelL;
        log.info("[member ptr]    fuel via member-function pointer: {:.0f} L", (first->*getter)());

        // --- polymorphism through pointers ------------------------------------------------------
        log.info("[polymorphism]  {}", first->describe());  // virtual dispatch picks the right override

        // --- clone: a new independent object owned by a unique_ptr -------------------------------
        std::unique_ptr<Aircraft> copy = first->clone();
        log.info("[clone]         copy at different address: {}", copy.get() != first);
    }

    // --- unique_ptr and ownership transfer -----------------------------------------------------
    auto helicopter = std::make_unique<Helicopter>("TOUR-01", "Tour helicopter", "Airbus Helicopters",
                                                   500.0, 150.0, 10.0, 250.0, 1000.0, false);
    log.info("[unique_ptr]    before move: pointer is {}", helicopter ? "valid" : "null");
    takeOwnership(fleet, std::move(helicopter));  // ownership now belongs to the fleet
    log.info("[unique_ptr]    after  move: pointer is {} (moved-from)", helicopter ? "valid" : "null");

    // --- shared_ptr / weak_ptr -------------------------------------------------------------------
    auto sharedMission = std::make_shared<Mission>(PatrolMission{"TOUR-AREA", 1.5});
    std::weak_ptr<Mission> observer = sharedMission;  // does NOT keep the object alive
    {
        std::shared_ptr<Mission> secondOwner = sharedMission;  // reference count = 2
        log.info("[shared_ptr]    use_count = {}", sharedMission.use_count());
    }
    log.info("[shared_ptr]    use_count = {} after the inner scope", sharedMission.use_count());
    sharedMission.reset();
    log.info("[weak_ptr]      expired = {} (lock() would return nullptr)", observer.expired());

    // --- reference_wrapper: references inside containers ------------------------------------------
    std::vector<std::reference_wrapper<const Aircraft>> byFuel;
    fleet.forEach([&byFuel](const Aircraft& a) { byFuel.emplace_back(a); });  // containers can't hold T&
    std::sort(byFuel.begin(), byFuel.end(),
              [](const Aircraft& a, const Aircraft& b) { return a.fuelL() > b.fuelL(); });
    if (!byFuel.empty()) {
        log.info("[ref_wrapper]   most fuel on board: {} ({:.0f} L)", byFuel.front().get().id(),
                 byFuel.front().get().fuelL());
    }

    // --- `this` ----------------------------------------------------------------------------------------
    if (Aircraft* tour = fleet.find("TOUR-01")) {
        // Each setter returns *this (an Aircraft&), which is what makes the chain possible.
        Aircraft& chained = tour->setCallsign("TOUR").setStatus(Status::Ready).setFuel(250.0);
        log.info("[this]          chained setters returned the same object: {}", &chained == tour);
    }
    log.info("=== End of tour ===");
}

}  // namespace aerofleet::examples
