#include <gmock/gmock.h>
#include <google/protobuf/json/json.h>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <utility>

#include "circuit_solver/api.h"
#include "circuit_solver/c_errors.h"
#include "circuit_solver/proto.h"
#include "circuitsolver/v2alpha1/circuit_graph_message.pb.h"
#include "test/utils.h"

// This is a C API so we expect non-owning memory references and uninitialized
// variables NOLINTBEGIN(cppcoreguidelines-owning-memory)
// NOLINTBEGIN(cppcoreguidelines-init-variables)

class CApiTest : public ::testing::Test {
 protected:
  // NOLINTBEGIN(cppcoreguidelines-non-private-member-variables-in-classes)
  proto::CircuitGraph cg{};

  proto::Vertex ref{};
  proto::Vertex v1{};
  proto::Vertex v2{};
  proto::Edge vs{};
  proto::Edge r1{};
  proto::Edge r2{};
  // NOLINTEND(cppcoreguidelines-non-private-member-variables-in-classes)

  void SetUp() override {
    ref.set_id(0);
    ref.set_voltage(0);

    v1.set_id(1);

    v2.set_id(2);

    vs.set_id(0);
    vs.set_to_id(v1.id());
    auto* voltageSource =
        new circuitsolver::v2alpha1::CircuitGraphMessage::Edge::VoltageSource{};
    voltageSource->set_voltage(5);
    vs.set_allocated_voltage_source(voltageSource);

    r1.set_id(1);
    r1.set_to_id(v2.id());
    auto* resistor1 =
        new circuitsolver::v2alpha1::CircuitGraphMessage::Edge::Resistor{};
    resistor1->set_resistance(2);
    r1.set_allocated_resistor(resistor1);

    r2.set_id(2);
    r2.set_to_id(ref.id());
    auto* resistor2 =
        new circuitsolver::v2alpha1::CircuitGraphMessage::Edge::Resistor{};
    resistor2->set_resistance(3);
    r2.set_allocated_resistor(resistor2);

    *ref.add_outgoing() = vs;
    *v1.add_outgoing() = r1;
    *v2.add_outgoing() = r2;

    *cg.add_vertices() = ref;
    *cg.add_vertices() = v1;
    *cg.add_vertices() = v2;
  }

  /// Checks that `outputGraph` has the same vertices and edges as `cg`,
  /// ignoring order
  void ExpectSameConnections(const proto::CircuitGraph& outputGraph) const {
    auto connections = [](const proto::CircuitGraph& graph) {
      std::map<int32_t, std::map<int32_t, std::pair<int32_t, int>>> result;
      for (const auto& vertex : graph.vertices()) {
        auto& outgoing = result[vertex.id()];
        for (const auto& edge : vertex.outgoing()) {
          outgoing.emplace(edge.id(), std::pair{edge.to_id(),
                                                edge.specific_branch_case()});
        }
      }
      return result;
    };
    EXPECT_EQ(connections(outputGraph), connections(cg));
  }
};

TEST_F(CApiTest, EdgesKeepIds) {
  int inputSize = static_cast<int>(cg.ByteSizeLong());
  char* inputBuffer = new char[inputSize];
  EXPECT_TRUE(cg.SerializeToArray(inputBuffer, inputSize));
  void* outputBuffer;
  int outputLength;
  solveGraphFromBuffer(inputBuffer, inputSize, &outputBuffer, &outputLength);
  auto outputGraph = proto::CircuitGraph();
  outputGraph.ParseFromArray(outputBuffer, outputLength);

  ExpectSameConnections(outputGraph);

  EXPECT_NO_THROW(destroyGraphBuffer(outputBuffer));
}

TEST_F(CApiTest, ErrorMessages) {
  EXPECT_STRNE(getErrorMessage(CIRCUITSOLVER_ERROR_FAILED_SERIALIZATION),
               "Unknown error");
  EXPECT_STRNE(getErrorMessage(CIRCUITSOLVER_ERROR_INVALID_INPUT),
               "Unknown error");
  EXPECT_STRNE(getErrorMessage(CIRCUITSOLVER_ERROR_NO_SOLUTION),
               "Unknown error");
  EXPECT_STRNE(getErrorMessage(CIRCUITSOLVER_ERROR_TOO_MANY_DISCONTINUITIES),
               "Unknown error");
  EXPECT_STRNE(getErrorMessage(CIRCUITSOLVER_ERROR_UNDERDETERMINED_SYSTEM),
               "Unknown error");
}

TEST_F(CApiTest, InvalidInput) {
  int inputSize = 1;
  char* buffer = new char[inputSize];
  void* outputBuffer;
  int outputSize;
  EXPECT_EQ(solveGraphFromBuffer(buffer, inputSize, &outputBuffer, &outputSize),
            CIRCUITSOLVER_ERROR_INVALID_INPUT);
}

TEST_F(CApiTest, WithJson) {
  std::string input{};
  auto status = google::protobuf::json::MessageToJsonString(cg, &input);
  ASSERT_TRUE(status.ok());
  char* outputBuffer;
  EXPECT_EQ(0, solveGraphFromJson(input.c_str(), &outputBuffer));
  auto outputGraph = proto::CircuitGraph();
  status =
      google::protobuf::json::JsonStringToMessage(outputBuffer, &outputGraph);
  ASSERT_TRUE(status.ok());

  ExpectSameConnections(outputGraph);

  EXPECT_NO_THROW(destroyGraphJson(outputBuffer));
}

// NOLINTEND(cppcoreguidelines-init-variables)
// NOLINTEND(cppcoreguidelines-owning-memory)
