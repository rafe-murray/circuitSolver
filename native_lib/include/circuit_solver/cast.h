#pragma once

#include <concepts>
namespace circuitsolver {

template <typename From, typename To>
concept Castable = requires(From from) {
  typename From::Kind;
  { from.kind() } -> std::same_as<typename From::Kind>;
  { To::isClassFor(&from) } -> std::same_as<bool>;
};

template <typename To, Castable<To> From>
To* dyn_cast(From* from) {
  if (To::isClassFor(from)) {
    return static_cast<To*>(from);
  }
  return nullptr;
}
}  // namespace circuitsolver
