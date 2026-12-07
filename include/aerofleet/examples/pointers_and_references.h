#pragma once

#include "aerofleet/domain/fleet.h"

namespace aerofleet::examples {

/// Guided tour (printed through the logger) of the C++ pointer/reference toolbox applied to the
/// domain: by value vs & vs const&, raw/unique/shared/weak pointers, reference_wrapper,
/// pointers to members, alignment, `this`. Run it with:  aerofleet_app --tour
///
/// Mutates `fleet` (adds and removes a temporary helicopter id "TOUR-01" is NOT removed:
/// the tour adds it once, so run it on a scratch fleet).
void runPointerReferenceTour(Fleet& fleet);

}  // namespace aerofleet::examples
