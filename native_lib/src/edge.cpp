#include "circuit_solver/edge.h"

#include <uuid.h>

#include <cassert>
#include <optional>
#include <utility>

#include "circuit_solver/arena.h"
#include "circuit_solver/branch.h"
#include "circuit_solver/proto.h"
#include "circuit_solver/vertex.h"

using circuitsolver::Arena;
using circuitsolver::branch::BranchConnections;
using circuitsolver::branch::CurrentSource;
using circuitsolver::branch::IdealDiode;
using circuitsolver::branch::IdealDiodeParameters;
using circuitsolver::branch::RealDiode;
using circuitsolver::branch::RealDiodeParameters;
using circuitsolver::branch::Resistor;
using circuitsolver::branch::VoltageSource;
using circuitsolver::branch::ZenerDiode;
using circuitsolver::branch::ZenerDiodeParameters;

using namespace circuitsolver::edge;

Edge::Edge(uuids::uuid id, Branch* branch) : id(id), branch(branch) {}

auto Edge::getId() const -> uuids::uuid { return id; };
auto Edge::getFrom() const -> Vertex { return branch->getFrom(); };
auto Edge::getTo() const -> Vertex { return branch->getTo(); };
/**
 * Returns an expression that represents the current through this branch, in
 * Amps
 */
auto Edge::getCurrent() const -> Expression { return branch->getCurrent(); }

auto Edge::getConstraint() const -> Expression {
  return branch->getConstraint();
}

void Edge::toProto(proto::Edge* proto) {
  branch->toProto(proto);
  proto->set_id(uuids::to_string(id));
}

inline auto parseCurrentSource(const proto::Edge& proto, const Vertex& from,
                               const Vertex& to, Arena& arena)
    -> CurrentSource* {
  assert(proto.specific_branch_case() == proto::Edge::kCurrentSource);
  Expression current{arena};
  if (proto.has_current()) {
    current = proto.current();
  }
  return arena.create<CurrentSource>(BranchConnections{.from = from, .to = to},
                                     current);
}

inline auto parseIdealDiode(const proto::Edge& proto, const Vertex& from,
                            const Vertex& to, Arena& arena) -> IdealDiode* {
  assert(proto.specific_branch_case() == proto::Edge::kIdealDiode);
  Expression current{arena};
  Expression voltage{arena};
  if (proto.has_current()) {
    current = proto.current();
  }
  if (proto.ideal_diode().has_voltage()) {
    voltage = proto.ideal_diode().voltage();
  }
  return arena.create<IdealDiode>(
      BranchConnections{.from = from, .to = to},
      IdealDiodeParameters{.voltage = voltage, .current = current});
}

inline auto parseRealDiode(const proto::Edge& proto, const Vertex& from,
                           const Vertex& to, Arena& arena) -> RealDiode* {
  assert(proto.specific_branch_case() == proto::Edge::kRealDiode);
  Expression i0{arena};
  Expression n{arena};
  Expression vt{arena};
  if (proto.real_diode().has_i0()) {
    i0 = proto.real_diode().i0();
  }
  if (proto.real_diode().has_n()) {
    n = proto.real_diode().n();
  }
  if (proto.real_diode().has_vt()) {
    vt = proto.real_diode().vt();
  }
  return arena.create<RealDiode>(
      BranchConnections{.from = from, .to = to},
      RealDiodeParameters{.i0 = i0, .n = n, .vt = vt});
}

auto Edge::fromProto(const proto::Edge& proto, const VertexMap& vertices,
                     Arena& arena) -> std::optional<Edge> {
  if (!proto.has_from_id() || !proto.has_to_id() || !proto.has_id()) {
    return std::nullopt;
  }
  std::optional<uuids::uuid> optionalFromId =
      uuids::uuid::from_string(proto.from_id());
  std::optional<uuids::uuid> optionalToId =
      uuids::uuid::from_string(proto.to_id());
  std::optional<uuids::uuid> optionalId = uuids::uuid::from_string(proto.id());
  if (!optionalId.has_value() || !optionalToId.has_value() ||
      !optionalFromId.has_value()) {
    return std::nullopt;
  }
  uuids::uuid id = optionalId.value();
  uuids::uuid fromId = optionalFromId.value();
  uuids::uuid toId = optionalToId.value();

  Branch* newBranch = nullptr;
  const Vertex& from = *vertices.at(fromId);
  const Vertex& to = *vertices.at(toId);
  switch (proto.specific_branch_case()) {
    case proto::Edge::kCurrentSource: {
      newBranch = parseCurrentSource(proto, from, to, arena);
      break;
    }
    case proto::Edge::kIdealDiode: {
      newBranch = parseIdealDiode(proto, from, to, arena);
      break;
    }
    case proto::Edge::kRealDiode: {
      newBranch = parseRealDiode(proto, from, to, arena);
      break;
    }
    case proto::Edge::kResistor: {
      Expression resistance{arena};
      if (proto.resistor().has_resistance()) {
        resistance = proto.resistor().resistance();
      }
      newBranch = arena.create<Resistor>(
          BranchConnections{.from = from, .to = to}, resistance);
      break;
    }
    case proto::Edge::kVoltageSource: {
      Expression voltage{arena};
      if (proto.voltage_source().has_voltage()) {
        voltage = proto.voltage_source().voltage();
      }
      newBranch = arena.create<VoltageSource>(
          BranchConnections{.from = from, .to = to}, voltage);
      break;
    }
    case proto::Edge::kZenerDiode: {
      Expression izt{arena};
      Expression rzt{arena};
      Expression vzt{arena};
      if (proto.zener_diode().has_izt()) {
        izt = proto.zener_diode().izt();
      }
      if (proto.zener_diode().has_rzt()) {
        rzt = proto.zener_diode().rzt();
      }
      if (proto.zener_diode().has_vzt()) {
        vzt = proto.zener_diode().vzt();
      }
      newBranch = arena.create<ZenerDiode>(
          BranchConnections{.from = from, .to = to},
          ZenerDiodeParameters{.izt = izt, .rzt = rzt, .vzt = vzt});
      break;
    }
    case proto::Edge::SPECIFIC_BRANCH_NOT_SET:
      return std::nullopt;
  }
  return Edge(id, newBranch);
}
