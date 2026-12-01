#include <absl/status/status.h>
#include <google/protobuf/json/json.h>
#include <google/protobuf/util/json_util.h>
#include <gtest/gtest.h>
#include <stduuid/uuid.h>

#include <string>

#include "circuit_solver/arena.h"
#include "circuit_solver/branch.h"
#include "circuit_solver/circuitGraph.h"
#include "circuit_solver/edge.h"
#include "circuit_solver/errors.h"
#include "circuit_solver/expression.h"
#include "circuit_solver/proto.h"
#include "circuit_solver/vertex.h"
#include "utils.h"

using circuitsolver::Arena;
using circuitsolver::branch::IdealDiode;
using circuitsolver::branch::RealDiode;
using circuitsolver::branch::Resistor;
using circuitsolver::branch::VoltageSource;
using circuitsolver::circuitgraph::CircuitGraph;
using circuitsolver::edge::Edge;
using circuitsolver::expression::Expression;
using circuitsolver::vertex::Vertex;
// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers)
// NOLINTBEGIN(readability-magic-numbers)

TEST(CircuitTest, BuildBasicCircuit) {
  Arena arena;
  CircuitGraph cg{arena};
  auto gen = getUuidGenerator();
  uuids::uuid vertexId0 = gen();
  uuids::uuid vertexId1 = gen();
  uuids::uuid vertexId2 = gen();
  uuids::uuid edgeId0 = gen();
  uuids::uuid edgeId1 = gen();
  uuids::uuid edgeId2 = gen();
  Vertex ref(arena, vertexId0, 0);
  Vertex v1(arena, vertexId1);
  Vertex v2(arena, vertexId2);
  Edge vs(arena, edgeId0,
          VoltageSource({.from = ref, .to = v1}, Expression(arena, 5)));
  Edge r1(arena, edgeId1,
          Resistor({.from = v1, .to = v2}, Expression(arena, 2)));
  Edge r2(arena, edgeId2,
          Resistor({.from = v2, .to = ref}, Expression(arena, 3)));
  EXPECT_TRUE(cg.addVertex(ref));
  EXPECT_TRUE(cg.addVertex(v1));
  EXPECT_TRUE(cg.addVertex(v2));
  EXPECT_TRUE(cg.addEdge(vs));
  EXPECT_TRUE(cg.addEdge(r1));
  EXPECT_TRUE(cg.addEdge(r2));
  ASSERT_TRUE(cg.solveCircuit().has_value());
  EXPECT_TRUE(IsWithinRelativeTolerance(ref.getVoltage().evaluate(), 0));
  EXPECT_TRUE(IsWithinRelativeTolerance(5, v1.getVoltage().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(3, v2.getVoltage().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(1, vs.getCurrent().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(1, r1.getCurrent().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(1, r2.getCurrent().evaluate()));
}

TEST(CircuitTest, RealDiode) {
  Arena arena;
  CircuitGraph cg{arena};
  auto gen = getUuidGenerator();
  uuids::uuid vertexId0 = gen();
  uuids::uuid vertexId1 = gen();
  uuids::uuid vertexId2 = gen();
  uuids::uuid vertexId3 = gen();
  uuids::uuid edgeId0 = gen();
  uuids::uuid edgeId1 = gen();
  uuids::uuid edgeId2 = gen();
  uuids::uuid edgeId3 = gen();
  uuids::uuid edgeId4 = gen();
  Vertex ref(arena, vertexId0, 0);
  Vertex v1(arena, vertexId1);
  Vertex v2(arena, vertexId2);
  Vertex vcc(arena, vertexId3, 15);
  Edge d(arena, edgeId0,
         RealDiode({.from = v1, .to = v2}, {
                                               .i0 = Expression(arena, 50e-12),
                                               .n = Expression(arena, 1.5),
                                               .vt = Expression(arena, 25e-3),
                                           }));
  Edge r1(arena, edgeId1,
          Resistor({.from = vcc, .to = v1}, Expression(arena, 2000)));
  Edge r2(arena, edgeId2,
          Resistor({.from = vcc, .to = v2}, Expression(arena, 3000)));
  Edge r3(arena, edgeId3,
          Resistor({.from = v1, .to = ref}, Expression(arena, 3000)));
  Edge r4(arena, edgeId4,
          Resistor({.from = v2, .to = ref}, Expression(arena, 3000)));
  EXPECT_TRUE(cg.addVertex(ref));
  EXPECT_TRUE(cg.addVertex(v1));
  EXPECT_TRUE(cg.addVertex(v2));
  EXPECT_TRUE(cg.addVertex(vcc));

  EXPECT_TRUE(cg.addEdge(d));
  EXPECT_TRUE(cg.addEdge(r1));
  EXPECT_TRUE(cg.addEdge(r2));
  EXPECT_TRUE(cg.addEdge(r3));
  EXPECT_TRUE(cg.addEdge(r4));

  ASSERT_TRUE(cg.solveCircuit().has_value());
  EXPECT_TRUE(IsWithinRelativeTolerance(8.595, v1.getVoltage().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(8.006, v2.getVoltage().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(337.17e-6, d.getCurrent().evaluate()));
}
TEST(CircuitTest, IdealDiode) {
  Arena arena;
  CircuitGraph cg{arena};
  auto gen = getUuidGenerator();
  uuids::uuid vertexId0 = gen();
  uuids::uuid vertexId1 = gen();
  uuids::uuid vertexId2 = gen();
  uuids::uuid vertexId3 = gen();
  uuids::uuid edgeId0 = gen();
  uuids::uuid edgeId1 = gen();
  uuids::uuid edgeId2 = gen();
  uuids::uuid edgeId3 = gen();
  uuids::uuid edgeId4 = gen();
  Vertex ref(arena, vertexId0, 0);
  Vertex v1(arena, vertexId1);
  Vertex v2(arena, vertexId2);
  Vertex vcc(arena, vertexId3, 15);
  Edge d(
      arena, edgeId0,
      IdealDiode({.from = v1, .to = v2}, {
                                             .voltage = Expression(arena, 0.7),
                                             .current = Expression(arena),
                                         }));
  Edge r1(arena, edgeId1,
          Resistor({.from = vcc, .to = v1}, Expression(arena, 2000)));
  Edge r2(arena, edgeId2,
          Resistor({.from = v1, .to = ref}, Expression(arena, 3000)));
  Edge r3(arena, edgeId3,
          Resistor({.from = vcc, .to = v2}, Expression(arena, 3000)));
  Edge r4(arena, edgeId4,
          Resistor({.from = v2, .to = ref}, Expression(arena, 3000)));
  EXPECT_TRUE(cg.addVertex(ref));
  EXPECT_TRUE(cg.addVertex(v1));
  EXPECT_TRUE(cg.addVertex(v2));
  EXPECT_TRUE(cg.addVertex(vcc));

  EXPECT_TRUE(cg.addEdge(d));
  EXPECT_TRUE(cg.addEdge(r1));
  EXPECT_TRUE(cg.addEdge(r2));
  EXPECT_TRUE(cg.addEdge(r3));
  EXPECT_TRUE(cg.addEdge(r4));

  auto result = cg.solveCircuit();
  ASSERT_TRUE(result) << result.error().message();
  EXPECT_TRUE(IsWithinRelativeTolerance(25.0 / 3, v1.getVoltage().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(25.0 / 3, v2.getVoltage().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(1.0 / 300, r1.getCurrent().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(1.0 / 360, r2.getCurrent().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(1.0 / 450, r3.getCurrent().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(1.0 / 360, r4.getCurrent().evaluate()));
  EXPECT_TRUE(IsWithinRelativeTolerance(1.0 / 1800, d.getCurrent().evaluate()));
}

TEST(CircuitTest, ContradictoryCircuitHasNoSolution) {
  Arena arena;
  CircuitGraph cg{arena};
  auto gen = getUuidGenerator();
  Vertex ref(arena, gen(), 0);
  Vertex v1(arena, gen());
  Edge vs1(arena, gen(),
           VoltageSource({.from = ref, .to = v1}, Expression(arena, 5)));
  Edge vs2(arena, gen(),
           VoltageSource({.from = ref, .to = v1}, Expression(arena, 10)));
  EXPECT_TRUE(cg.addVertex(ref));
  EXPECT_TRUE(cg.addVertex(v1));
  EXPECT_TRUE(cg.addEdge(vs1));
  EXPECT_TRUE(cg.addEdge(vs2));

  auto result = cg.solveCircuit();
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().type(),
            circuitsolver::errors::ErrorType::NoSolution);
}

TEST(CircuitTest, FloatingNodesAreUnderdetermined) {
  Arena arena;
  CircuitGraph cg{arena};
  auto gen = getUuidGenerator();
  Vertex ref(arena, gen(), 0);
  Vertex v1(arena, gen());
  // v2 and v3 are only connected to each other, so their voltages are arbitrary
  Vertex v2(arena, gen());
  Vertex v3(arena, gen());
  Edge vs(arena, gen(),
          VoltageSource({.from = ref, .to = v1}, Expression(arena, 5)));
  Edge r1(arena, gen(),
          Resistor({.from = v1, .to = ref}, Expression(arena, 1000)));
  Edge r2(arena, gen(),
          Resistor({.from = v2, .to = v3}, Expression(arena, 1000)));
  EXPECT_TRUE(cg.addVertex(ref));
  EXPECT_TRUE(cg.addVertex(v1));
  EXPECT_TRUE(cg.addVertex(v2));
  EXPECT_TRUE(cg.addVertex(v3));
  EXPECT_TRUE(cg.addEdge(vs));
  EXPECT_TRUE(cg.addEdge(r1));
  EXPECT_TRUE(cg.addEdge(r2));

  auto result = cg.solveCircuit();
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().type(),
            circuitsolver::errors::ErrorType::UnderdeterminedSystem);
}

// TODO: update these files
TEST(CircuitTest, BasicCircuitFromProtobuf) {
  auto cgmUnsolved = GetMessageFromJsonFile("001-unsolved.json");
  Arena arena;
  auto* cgUnsolved = CircuitGraph::fromProto(cgmUnsolved, arena);
  ASSERT_NE(cgUnsolved, nullptr);
  auto result = cgUnsolved->solveCircuit();
  ASSERT_TRUE(result.has_value());

  auto cgmSolved = GetMessageFromJsonFile("001-solved.json");
  EXPECT_PRED_FORMAT2(IsEqual, cgUnsolved->toProto(), cgmSolved);
}

// TODO: mock the UUID generation for better consistency
TEST(CircuitTest, BasicCircuitToProtobuf) {
  Arena arena;
  CircuitGraph cg{arena};
  auto gen = getUuidGenerator();
  uuids::uuid vertexId0 = gen();
  uuids::uuid vertexId1 = gen();
  uuids::uuid vertexId2 = gen();
  uuids::uuid edgeId0 = gen();
  uuids::uuid edgeId1 = gen();
  uuids::uuid edgeId2 = gen();
  Vertex ref(arena, vertexId0, 0);
  Vertex v1(arena, vertexId1);
  Vertex v2(arena, vertexId2);
  Edge vs(arena, edgeId0,
          VoltageSource({.from = ref, .to = v1}, Expression(arena, 5)));
  Edge r1(arena, edgeId1,
          Resistor({.from = v1, .to = v2}, Expression(arena, 2)));
  Edge r2(arena, edgeId2,
          Resistor({.from = v2, .to = ref}, Expression(arena, 3)));
  EXPECT_TRUE(cg.addVertex(ref));
  EXPECT_TRUE(cg.addVertex(v1));
  EXPECT_TRUE(cg.addVertex(v2));
  EXPECT_TRUE(cg.addEdge(vs));
  EXPECT_TRUE(cg.addEdge(r1));
  EXPECT_TRUE(cg.addEdge(r2));
  auto result = cg.solveCircuit();
  ASSERT_TRUE(result.has_value());
  auto buffer = cg.toProto();
  std::string output;
  absl::Status status =
      google::protobuf::json::MessageToJsonString(buffer, &output);
  ASSERT_TRUE(status.ok());
}

// NOLINTEND(readability-magic-numbers)
// NOLINTEND(cppcoreguidelines-avoid-magic-numbers)
