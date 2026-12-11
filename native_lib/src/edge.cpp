#include "circuit_solver/edge.h"

#include <cassert>
#include <memory>
#include <optional>
#include <utility>

#include "circuit_solver/branch.h"
#include "circuit_solver/proto.h"
#include "circuit_solver/util.h"
#include "circuit_solver/vertex.h"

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

Edge::Edge(Id id, std::unique_ptr<Branch> branch)
    : id(id), branch(std::move(branch)) {}

Edge::Edge(const Edge& other) : id(other.id), branch(other.branch->copy()) {}

auto Edge::getId() const -> Id { return id; };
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
  proto->set_id(id.value);
}

inline auto parseCurrentSource(const proto::Edge& proto, const Vertex& from,
                               const Vertex& to)
    -> std::unique_ptr<CurrentSource> {
  assert(proto.specific_branch_case() == proto::Edge::kCurrentSource);
  Expression current{};
  if (proto.has_current()) {
    current = proto.current();
  }
  return std::make_unique<CurrentSource>(
      BranchConnections{.from = from, .to = to}, current);
}

inline auto parseIdealDiode(const proto::Edge& proto, const Vertex& from,
                            const Vertex& to) {
  assert(proto.specific_branch_case() == proto::Edge::kIdealDiode);
  Expression current{};
  Expression voltage{};
  if (proto.has_current()) {
    current = proto.current();
  }
  if (proto.ideal_diode().has_voltage()) {
    voltage = proto.ideal_diode().voltage();
  }
  return std::make_unique<IdealDiode>(
      BranchConnections{.from = from, .to = to},
      IdealDiodeParameters{.voltage = voltage, .current = current});
}

inline auto parseRealDiode(const proto::Edge& proto, const Vertex& from,
                           const Vertex& to) -> std::unique_ptr<RealDiode> {
  assert(proto.specific_branch_case() == proto::Edge::kRealDiode);
  Expression i0{};
  Expression n{};
  Expression vt{};
  if (proto.real_diode().has_i0()) {
    i0 = proto.real_diode().i0();
  }
  if (proto.real_diode().has_n()) {
    n = proto.real_diode().n();
  }
  if (proto.real_diode().has_vt()) {
    vt = proto.real_diode().vt();
  }
  return std::make_unique<RealDiode>(
      BranchConnections{.from = from, .to = to},
      RealDiodeParameters{.i0 = i0, .n = n, .vt = vt});
}

auto Edge::fromProto(const Vertex& from, const proto::Edge& proto,
                     const VertexMap& vertices) -> std::optional<Edge> {
  if (!proto.has_id() || !proto.has_to_id()) {
    return std::nullopt;
  }
  auto id = Id{proto.id()};
  auto toEntry = vertices.find(Id{proto.to_id()});
  if (toEntry == vertices.end()) {
    return std::nullopt;
  }
  std::unique_ptr<Branch> newBranch;
  const Vertex& to = *toEntry->second;
  switch (proto.specific_branch_case()) {
    case proto::Edge::kCurrentSource: {
      newBranch = parseCurrentSource(proto, from, to);
      break;
    }
    case proto::Edge::kIdealDiode: {
      newBranch = parseIdealDiode(proto, from, to);
      break;
    }
    case proto::Edge::kRealDiode: {
      newBranch = parseRealDiode(proto, from, to);
      break;
    }
    case proto::Edge::kResistor: {
      Expression resistance;
      if (proto.resistor().has_resistance()) {
        resistance = proto.resistor().resistance();
      }
      newBranch = std::make_unique<Resistor>(
          BranchConnections{.from = from, .to = to}, resistance);
      break;
    }
    case proto::Edge::kVoltageSource: {
      Expression voltage;
      if (proto.voltage_source().has_voltage()) {
        voltage = proto.voltage_source().voltage();
      }
      newBranch = std::make_unique<VoltageSource>(
          BranchConnections{.from = from, .to = to}, voltage);
      break;
    }
    case proto::Edge::kZenerDiode: {
      Expression izt;
      Expression rzt;
      Expression vzt;
      if (proto.zener_diode().has_izt()) {
        izt = proto.zener_diode().izt();
      }
      if (proto.zener_diode().has_rzt()) {
        rzt = proto.zener_diode().rzt();
      }
      if (proto.zener_diode().has_vzt()) {
        vzt = proto.zener_diode().vzt();
      }
      newBranch = std::make_unique<ZenerDiode>(
          BranchConnections{.from = from, .to = to},
          ZenerDiodeParameters{.izt = izt, .rzt = rzt, .vzt = vzt});
      break;
    }
    case proto::Edge::SPECIFIC_BRANCH_NOT_SET:
      return std::nullopt;
  }
  return Edge(id, std::move(newBranch));
}
