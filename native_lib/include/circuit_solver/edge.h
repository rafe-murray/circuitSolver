#pragma once

#include <memory>
#include <optional>
#include <unordered_map>

#include "circuit_solver/branch.h"
#include "circuit_solver/expression.h"
#include "circuit_solver/proto.h"
#include "circuit_solver/util.h"
#include "circuit_solver/vertex.h"

namespace circuitsolver::edge {
using circuitsolver::branch::Branch;
using circuitsolver::expression::Expression;
using circuitsolver::vertex::Vertex;
using circuitsolver::vertex::VertexMap;

/// Represents a circuit component
class Edge {
 public:
  /// Creates a new `Edge`
  Edge(Id id, std::unique_ptr<Branch> branch);
  template <typename T>
  Edge(Id id, const T& branch) : id(id), branch(std::make_unique<T>(branch)) {};

  Edge(const Edge& other);
  auto operator=(const Edge& other) -> Edge&;
  Edge(Edge&& rhs) noexcept = default;
  auto operator=(Edge&& other) noexcept -> Edge& = default;
  ~Edge() = default;

  [[nodiscard]] auto getId() const -> Id;
  [[nodiscard]] auto getFrom() const -> Vertex;
  [[nodiscard]] auto getTo() const -> Vertex;
  /**
   * Returns an expression that represents the current through this branch, in
   * Amps
   */
  [[nodiscard]] auto getCurrent() const -> Expression;

  [[nodiscard]] auto getConstraint() const -> Expression;
  void toProto(proto::Edge* proto);
  /// Creates an `Edge` from a protobuf message
  ///
  /// @param id the id to give the new `Edge`. Edges have no id in the protobuf
  /// representation, so it is up to the caller to assign a unique one
  /// @param from the `Vertex` whose `outgoing` list contains `proto`
  /// @param proto the protobuf representation of the edge
  /// @param vertices the vertices that `proto.to_id()` is looked up in
  /// @return the edge from the message or `std::nullopt`
  static auto fromProto(Id id, const Vertex& from, const proto::Edge& proto,
                        const VertexMap& vertices) -> std::optional<Edge>;

 private:
  // Identifier for the branch, should be unique to a graph
  Id id;
  std::unique_ptr<Branch> branch;
};

using EdgeMap = std::unordered_map<Id, std::unique_ptr<Edge>>;

}  // namespace circuitsolver::edge
