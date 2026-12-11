#include <absl/status/status.h>
#include <google/protobuf/json/json.h>
#include <google/protobuf/util/json_util.h>
#include <gtest/gtest.h>

#include <string>
#include <utility>

#include "circuit_solver/branch.h"
#include "circuit_solver/circuitGraph.h"
#include "circuit_solver/edge.h"
#include "circuit_solver/errors.h"
#include "circuit_solver/proto.h"
#include "circuit_solver/util.h"
#include "circuit_solver/vertex.h"
#include "utils.h"

using circuitsolver::Id;
using circuitsolver::branch::IdealDiode;
using circuitsolver::branch::RealDiode;
using circuitsolver::branch::Resistor;
using circuitsolver::branch::VoltageSource;
using circuitsolver::circuitgraph::CircuitGraph;
using circuitsolver::edge::Edge;
using circuitsolver::vertex::Vertex;

TEST(CircuitTest, BuildBasicCircuit) {
  CircuitGraph cg;
  Id vertexId0{0};
  Id vertexId1{1};
  Id vertexId2{2};
  Id edgeId0{0};
  Id edgeId1{1};
  Id edgeId2{2};
  Vertex ref(vertexId0, 0);
  Vertex v1(vertexId1);
  Vertex v2(vertexId2);
  Edge vs = Edge(edgeId0, VoltageSource({.from = ref, .to = v1}, 5));
  Edge r1 = Edge(edgeId1, Resistor({.from = v1, .to = v2}, 2));
  Edge r2 = Edge(edgeId2, Resistor({.from = v2, .to = ref}, 3));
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
  CircuitGraph cg;
  Id vertexId0{0};
  Id vertexId1{1};
  Id vertexId2{2};
  Id vertexId3{3};
  Id edgeId0{0};
  Id edgeId1{1};
  Id edgeId2{2};
  Id edgeId3{3};
  Id edgeId4{4};
  Vertex ref(vertexId0, 0);
  Vertex v1(vertexId1);
  Vertex v2(vertexId2);
  Vertex vcc(vertexId3, 15);
  Edge d(edgeId0, RealDiode({.from = v1, .to = v2},
                            {.i0 = 50e-12, .n = 1.5, .vt = 25e-3}));
  Edge r1(edgeId1, Resistor({.from = vcc, .to = v1}, 2000));
  Edge r2(edgeId2, Resistor({.from = vcc, .to = v2}, 3000));
  Edge r3(edgeId3, Resistor({.from = v1, .to = ref}, 3000));
  Edge r4(edgeId4, Resistor({.from = v2, .to = ref}, 3000));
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
  CircuitGraph cg;
  Id vertexId0{0};
  Id vertexId1{1};
  Id vertexId2{2};
  Id vertexId3{3};
  Id edgeId0{0};
  Id edgeId1{1};
  Id edgeId2{2};
  Id edgeId3{3};
  Id edgeId4{4};
  Vertex ref(vertexId0, 0);
  Vertex v1(vertexId1);
  Vertex v2(vertexId2);
  Vertex vcc(vertexId3, 15);
  Edge d(edgeId0, IdealDiode({.from = v1, .to = v2}, {.voltage = 0.7}));
  Edge r1(edgeId1, Resistor({.from = vcc, .to = v1}, 2000));
  Edge r2(edgeId2, Resistor({.from = v1, .to = ref}, 3000));
  Edge r3(edgeId3, Resistor({.from = vcc, .to = v2}, 3000));
  Edge r4(edgeId4, Resistor({.from = v2, .to = ref}, 3000));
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
  CircuitGraph cg;
  Vertex ref(Id{0}, 0);
  Vertex v1(Id{1});
  Edge vs1(Id{0}, VoltageSource({.from = ref, .to = v1}, 5));
  Edge vs2(Id{1}, VoltageSource({.from = ref, .to = v1}, 10));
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
  CircuitGraph cg;
  Vertex ref(Id{0}, 0);
  Vertex v1(Id{1});
  // v2 and v3 are only connected to each other, so their voltages are arbitrary
  Vertex v2(Id{2});
  Vertex v3(Id{3});
  Edge vs(Id{0}, VoltageSource({.from = ref, .to = v1}, 5));
  Edge r1(Id{1}, Resistor({.from = v1, .to = ref}, 1000));
  Edge r2(Id{2}, Resistor({.from = v2, .to = v3}, 1000));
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

TEST(CircuitTest, BasicCircuitFromProtobuf) {
  auto cgmUnsolved = GetMessageFromJsonFile("001-unsolved.json");
  auto cgOptionalUnsolved = CircuitGraph::fromProto(cgmUnsolved);
  ASSERT_TRUE(cgOptionalUnsolved.has_value());
  auto cgUnsolved = std::move(cgOptionalUnsolved.value());
  auto result = cgUnsolved->solveCircuit();
  ASSERT_TRUE(result.has_value());

  auto cgmSolved = GetMessageFromJsonFile("001-solved.json");
  EXPECT_PRED_FORMAT2(IsEqual, cgUnsolved->toProto(), cgmSolved);
}

TEST(CircuitTest, BasicCircuitToProtobuf) {
  CircuitGraph cg;
  Id vertexId0{0};
  Id vertexId1{1};
  Id vertexId2{2};
  Id edgeId0{0};
  Id edgeId1{1};
  Id edgeId2{2};
  Vertex ref(vertexId0, 0);
  Vertex v1(vertexId1);
  Vertex v2(vertexId2);
  Edge vs = Edge(edgeId0, VoltageSource({.from = ref, .to = v1}, 5));
  Edge r1 = Edge(edgeId1, Resistor({.from = v1, .to = v2}, 2));
  Edge r2 = Edge(edgeId2, Resistor({.from = v2, .to = ref}, 3));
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

TEST(CircuitTest, SelfLoopIsSerializedOnce) {
  CircuitGraph cg;
  Vertex ref(Id{0}, 0);
  Vertex v1(Id{1});
  Edge vs(Id{0}, VoltageSource({.from = ref, .to = v1}, 5));
  Edge r1(Id{1}, Resistor({.from = v1, .to = ref}, 5));
  Edge loop(Id{2}, Resistor({.from = v1, .to = v1}, 1));
  EXPECT_TRUE(cg.addVertex(ref));
  EXPECT_TRUE(cg.addVertex(v1));
  EXPECT_TRUE(cg.addEdge(vs));
  EXPECT_TRUE(cg.addEdge(r1));
  EXPECT_TRUE(cg.addEdge(loop));
  ASSERT_TRUE(cg.solveCircuit().has_value());

  auto message = cg.toProto();
  int loopCount = 0;
  for (const auto& vertex : message.vertices()) {
    for (const auto& edge : vertex.outgoing()) {
      if (edge.id() == loop.getId().value) {
        loopCount++;
      }
    }
  }
  EXPECT_EQ(loopCount, 1);
}

// TEST(CircuitTest, LargeCircuit) {}
