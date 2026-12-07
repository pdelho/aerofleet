#pragma once

namespace aerofleet::utils {

/// Helper to build a visitor out of several lambdas (used with std::visit).
///
/// C++17 features shown: variadic templates, pack expansion in a using-declaration
/// (`using Ts::operator()...`) and class template argument deduction guides.
template <class... Ts>
struct overloaded : Ts... {
    using Ts::operator()...;
};

/// Deduction guide: lets us write `overloaded{ lambda1, lambda2 }` without <...>.
template <class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

}  // namespace aerofleet::utils
