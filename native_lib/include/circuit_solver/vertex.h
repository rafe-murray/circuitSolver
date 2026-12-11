#pragma once

#include <memory>
#include <optional>
#include <unordered_map>

#include "circuit_solver/expression.h"
#include "circuit_solver/proto.h"
#include "circuit_solver/util.h"

namespace circuitsolver::vertex {
using circuitsolver::expression::Expression;
// TODO: add a cpp file
class Vertex {
 public:
  Vertex(Id id, double voltage) : id(id), voltage(voltage) {}
  explicit Vertex(Id id) : id(id) {}
  // For maps
  Vertex() = default;
  auto operator==(const Vertex& rhs) const -> bool { return id == rhs.id; }
  auto getVoltage() const -> Expression { return voltage; };
  auto getId() const -> Id { return id; };
  void toProto(proto::Vertex* proto) {
    proto->set_id(id.value);
    proto->set_voltage(voltage.evaluate());
  }
  static auto fromProto(const proto::Vertex& proto) -> std::optional<Vertex> {
    if (!proto.has_id()) {
      return std::nullopt;
    }
    auto id = Id{proto.id()};
    if (proto.has_voltage()) {
      return Vertex(id, proto.voltage());
    }
    return Vertex(id);
  }

 private:
  Id id;
  Expression voltage;
};
using VertexMap = std::unordered_map<Id, std::unique_ptr<Vertex>>;
}  // namespace circuitsolver::vertex
