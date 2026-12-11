#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>

namespace circuitsolver {
struct Id {
  std::int32_t value;
  explicit Id(int32_t value) : value(value) {}
  Id() : value{} {}
  auto operator==(const Id other) const -> bool { return value == other.value; }
};
}  // namespace circuitsolver

template <>
struct std::hash<circuitsolver::Id> {
  auto operator()(const circuitsolver::Id id) const noexcept -> std::size_t {
    return std::hash<std::int32_t>{}(id.value);
  }
};
