#pragma once

#include <stduuid/uuid.h>

#include <memory_resource>
#include <optional>
#include <string>
#include <unordered_map>

#include "circuit_solver/arena.h"
#include "circuit_solver/expression.h"
#include "circuit_solver/proto.h"

namespace circuitsolver::vertex {
using circuitsolver::expression::Expression;
// TODO: add a cpp file
class Vertex {
 public:
  Vertex(Arena& arena, uuids::uuid id, double voltage)
      : id(id), voltage(arena, voltage) {}
  Vertex(Arena& arena, uuids::uuid id) : id(id), voltage(arena) {}
  auto operator==(const Vertex& rhs) const -> bool { return id == rhs.id; }
  auto getVoltage() const -> Expression { return voltage; };
  auto getId() const -> uuids::uuid { return id; };
  void toProto(proto::Vertex* proto) {
    std::string idString = uuids::to_string(id);
    proto->set_id(idString);
    proto->set_voltage(voltage.evaluate());
  }
  static auto fromProto(const proto::Vertex& proto, Arena& arena)
      -> std::optional<Vertex> {
    if (!proto.has_id()) {
      return std::nullopt;
    }
    std::optional<uuids::uuid> optionalId =
        uuids::uuid::from_string(proto.id());
    if (!optionalId.has_value()) {
      return std::nullopt;
    }
    uuids::uuid id = optionalId.value();
    if (proto.has_voltage()) {
      return Vertex(arena, id, proto.voltage());
    }
    return Vertex(arena, id);
  }

 private:
  uuids::uuid id;
  Expression voltage;
};
/// Map of vertex id to a `Vertex` allocated in an `Arena`
using VertexMap = std::pmr::unordered_map<uuids::uuid, Vertex*>;
}  // namespace circuitsolver::vertex
