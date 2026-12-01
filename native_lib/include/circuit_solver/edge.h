#pragma once

#include <stduuid/uuid.h>

#include <memory_resource>
#include <optional>
#include <unordered_map>

#include "circuit_solver/arena.h"
#include "circuit_solver/branch.h"
#include "circuit_solver/expression.h"
#include "circuit_solver/proto.h"
#include "circuit_solver/vertex.h"

namespace circuitsolver::edge {
using circuitsolver::branch::Branch;
using circuitsolver::expression::Expression;
using circuitsolver::vertex::Vertex;
using circuitsolver::vertex::VertexMap;

/// Represents a circuit component
///
/// The `Branch` is owned by an `Arena`, so copies of an `Edge` share it
class Edge {
 public:
  /// Creates a new `Edge`
  ///
  /// @param id the id of the edge
  /// @param branch the branch of the edge, allocated in an `Arena`
  Edge(uuids::uuid id, Branch* branch);

  /// Creates a new `Edge` with a copy of `branch` allocated in `arena`
  template <typename T>
  Edge(Arena& arena, uuids::uuid id, const T& branch)
      : id(id), branch(arena.create<T>(branch)) {};

  [[nodiscard]] auto getId() const -> uuids::uuid;
  [[nodiscard]] auto getFrom() const -> Vertex;
  [[nodiscard]] auto getTo() const -> Vertex;
  /**
   * Returns an expression that represents the current through this branch, in
   * Amps
   */
  [[nodiscard]] auto getCurrent() const -> Expression;

  [[nodiscard]] auto getConstraint() const -> Expression;
  void toProto(proto::Edge* proto);
  static auto fromProto(const proto::Edge& proto, const VertexMap& vertices,
                        Arena& arena) -> std::optional<Edge>;

 private:
  // Identifier for the branch, should be unique to a graph
  uuids::uuid id;
  Branch* branch;
};

/// Map of edge id to an `Edge` allocated in an `Arena`
using EdgeMap = std::pmr::unordered_map<uuids::uuid, Edge*>;

}  // namespace circuitsolver::edge
