#include "circuit_solver/api.h"

#include <absl/status/status.h>
#include <fmt/format.h>
#include <google/protobuf/json/json.h>
#include <google/protobuf/util/json_util.h>

#include <cstddef>
#include <cstring>
#include <expected>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

#include "circuit_solver/arena.h"
#include "circuit_solver/c_errors.h"
#include "circuit_solver/circuitGraph.h"
#include "circuit_solver/errors.h"
#include "circuit_solver/proto.h"

void destroyGraphBuffer(void* graphBuffer) { operator delete(graphBuffer); }
// NOLINTBEGIN(cppcoreguidelines-owning-memory)
void destroyGraphJson(const char* graphJson) { delete[] graphJson; }
// NOLINTEND(cppcoreguidelines-owning-memory)

auto getErrorMessage(circuitsolver_error_t errorNumber) -> const char* {
  const std::unordered_map<int, const char*> errorMessages = {
      {CIRCUITSOLVER_ERROR_NO_ERROR, "No error"},
      {CIRCUITSOLVER_ERROR_INVALID_INPUT, "Invalid input"},
      {CIRCUITSOLVER_ERROR_NO_SOLUTION, "No solution"},
      {CIRCUITSOLVER_ERROR_FAILED_SERIALIZATION, "Failed serialization"},
      {
          CIRCUITSOLVER_ERROR_TOO_MANY_DISCONTINUITIES,
          "Too many discontinuities",
      },
      {CIRCUITSOLVER_ERROR_UNDERDETERMINED_SYSTEM, "Underdetermined system"},
  };
  auto it = errorMessages.find(errorNumber);
  if (it != errorMessages.end()) {
    return it->second;
  }
  return "Unknown error";
}

auto solveGraphFromBuffer(void* inputBuffer, int inputLength,
                          void** outputBuffer, int* outputLength)
    -> circuitsolver_error_t {
  using namespace circuitsolver;
  Arena arena{};
  auto* message = arena.create<proto::CircuitGraph>();
  bool success = message->ParseFromArray(inputBuffer, inputLength);
  if (!success) {
    return CIRCUITSOLVER_ERROR_INVALID_INPUT;
  }
  auto maybeOutput = solveCircuit(*message, arena);
  if (!maybeOutput) {
    const auto& error = maybeOutput.error();
    return static_cast<circuitsolver_error_t>(std::to_underlying(error.type()));
  }
  const auto& output = maybeOutput.value();
  size_t length = output.ByteSizeLong();
  if (length > std::numeric_limits<int>::max()) {
    // Message was too big
    return CIRCUITSOLVER_ERROR_FAILED_SERIALIZATION;
  }
  *outputLength = static_cast<int>(length);
  *outputBuffer = operator new(*outputLength);
  success = output.SerializeToArray(*outputBuffer, *outputLength);
  if (!success) {
    return CIRCUITSOLVER_ERROR_FAILED_SERIALIZATION;
  }
  return CIRCUITSOLVER_ERROR_NO_ERROR;
}

auto solveGraphFromJson(const char* inputJson, char** outputJson)
    -> circuitsolver_error_t {
  using namespace circuitsolver;
  Arena arena{};
  auto* message = arena.create<proto::CircuitGraph>();
  auto status = google::protobuf::json::JsonStringToMessage(inputJson, message);
  if (!status.ok()) {
    return CIRCUITSOLVER_ERROR_INVALID_INPUT;
  }
  auto maybeOutput = solveCircuit(*message, arena);
  if (!maybeOutput) {
    const auto& error = maybeOutput.error();
    return static_cast<circuitsolver_error_t>(std::to_underlying(error.type()));
  }
  const auto& output = maybeOutput.value();
  std::string outputString;
  status = google::protobuf::json::MessageToJsonString(output, &outputString);
  if (!status.ok()) {
    return CIRCUITSOLVER_ERROR_FAILED_SERIALIZATION;
  }
  // std::string makes no guarantees about heap allocation so we need to copy to
  // our own heap-allocated char buffer
  // NOLINTBEGIN(cppcoreguidelines-owning-memory)
  *outputJson = new char[outputString.size()];
  // NOLINTEND(cppcoreguidelines-owning-memory)
  memcpy(*outputJson, outputString.c_str(), outputString.size());
  return CIRCUITSOLVER_ERROR_NO_ERROR;
}

namespace circuitsolver {

auto solveCircuit(const proto::CircuitGraph& input, Arena& arena)
    -> std::expected<proto::CircuitGraph, Error> {
  auto* circuitGraph = circuitgraph::CircuitGraph::fromProto(input, arena);
  if (circuitGraph == nullptr) {
    return std::unexpected{Error{
        errors::ErrorType::InvalidInput,
        "Protobuf did not match the expected schema for a circuit graph"}};
  }
  return circuitGraph->solveCircuit().transform(
      [](const circuitgraph::CircuitGraph& graph) -> proto::CircuitGraph {
        return graph.toProto();
      });
}

auto solveCircuit(const proto::CircuitGraph& input)
    -> std::expected<proto::CircuitGraph, Error> {
  Arena arena{};
  return solveCircuit(input, arena);
}

auto solveGraphFromJson(std::string_view input)
    -> std::expected<std::string, Error> {
  Arena arena{};
  auto* message = arena.create<proto::CircuitGraph>();
  auto status = google::protobuf::json::JsonStringToMessage(input, message);
  if (!status.ok()) {
    return std::unexpected{Error{errors::ErrorType::InvalidInput,
                                 fmt::format("Invalid input json: {}", input)}};
  }
  auto maybeOutput = solveCircuit(*message, arena);
  if (!maybeOutput) {
    return std::unexpected{maybeOutput.error()};
  }
  auto output = maybeOutput.value();

  std::string outputString;
  status = google::protobuf::json::MessageToJsonString(output, &outputString);
  if (!status.ok()) {
    return std::unexpected{Error{errors::ErrorType::FailedSerialization,
                                 "Could not serialize the solved circuit"}};
  }
  return outputString;
}

auto solveGraphFromString(std::string_view input)
    -> std::expected<std::string, Error> {
  Arena arena{};
  auto* message = arena.create<proto::CircuitGraph>();
  bool success = message->ParseFromString(input);
  if (!success) {
    return std::unexpected{
        Error{
            errors::ErrorType::InvalidInput,
            "Could not parse input data",
        },
    };
  }
  auto maybeOutput = solveCircuit(*message, arena);
  if (!maybeOutput) {
    return std::unexpected{maybeOutput.error()};
  }
  auto output = maybeOutput.value();
  std::string outputString;
  success = output.SerializeToString(&outputString);
  if (!success) {
    return std::unexpected{
        Error{errors::ErrorType::FailedSerialization, "Failed serialization"}};
  }
  return outputString;
}

}  // namespace circuitsolver
