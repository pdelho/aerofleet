#pragma once

#include <stdexcept>

namespace aerofleet {

/// Root of the project's exception hierarchy: catch this to handle any domain error.
class AeroFleetError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;  // inherit constructors
};

/// Problems reading or interpreting the .properties configuration.
class ConfigError final : public AeroFleetError {
public:
    using AeroFleetError::AeroFleetError;
};

/// Problems reading or interpreting CSV data (missing file, bad number, ...).
class DataError final : public AeroFleetError {
public:
    using AeroFleetError::AeroFleetError;
};

}  // namespace aerofleet
