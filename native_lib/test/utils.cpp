#include "utils.h"

#include <absl/status/status.h>
#include <google/protobuf/json/json.h>
#include <google/protobuf/util/field_comparator.h>
#include <google/protobuf/util/json_util.h>
#include <google/protobuf/util/message_differencer.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>

#include "circuit_solver/proto.h"
#include "gtest/gtest.h"

using google::protobuf::json::MessageToJsonString;
using google::protobuf::util::DefaultFieldComparator;
using google::protobuf::util::MessageDifferencer;

auto IsEqual(const char* actualExpression, const char* expectedExpression,
             const proto::CircuitGraph& actual,
             const proto::CircuitGraph& expected) -> testing::AssertionResult {
  auto comparator = DefaultFieldComparator{};
  comparator.set_float_comparison(DefaultFieldComparator::APPROXIMATE);
  // Like IsWithinRelativeTolerance, fall back to an absolute tolerance near 0
  comparator.SetDefaultFractionAndMargin(defaultRelativeTolerance,
                                         defaultRelativeTolerance);
  auto differencer = MessageDifferencer{};
  differencer.set_field_comparator(&comparator);
  // The order of vertices and of each vertex's outgoing edges is not
  // significant
  const auto* vertexDescriptor = proto::Vertex::descriptor();
  differencer.TreatAsMap(
      proto::CircuitGraph::descriptor()->FindFieldByName("vertices"),
      vertexDescriptor->FindFieldByName("id"));
  differencer.TreatAsMap(vertexDescriptor->FindFieldByName("outgoing"),
                         proto::Edge::descriptor()->FindFieldByName("id"));
  if (differencer.Compare(actual, expected)) {
    return testing::AssertionSuccess();
  }
  std::string actualJson{};
  std::string expectedJson{};
  (void)MessageToJsonString(actual, &actualJson);
  (void)MessageToJsonString(expected, &expectedJson);
  return testing::AssertionFailure() << "Value of: IsEqual(" << actualExpression
                                     << ", " << expectedExpression << ")\n"
                                     << "  Actual: " << actualJson << "\n"
                                     << "  Expected: " << expectedJson;
}

auto IsWithinRelativeTolerance(double expected, double actual, double tol)
    -> testing::AssertionResult {
  bool succeeded{};
  if (expected == 0) {
    succeeded = fabs(expected - actual) <= tol;
  } else {
    succeeded = fabs(expected - actual) / fabs(expected) <= tol;
  }
  if (succeeded) {
    return testing::AssertionSuccess();
  }
  return testing::AssertionFailure()
         << "Expected " << expected << " but got " << actual
         << " which was not within the relative tolerance of " << tol;
}

auto GetMessageFromJsonFile(const char* filename) -> proto::CircuitGraph {
  proto::CircuitGraph cgm;
  std::filesystem::path filePath =
      std::filesystem::path(TEST_DATA_DIR) / filename;
  std::ifstream ifs(filePath);

  std::string content((std::istreambuf_iterator<char>(ifs)),
                      std::istreambuf_iterator<char>());
  // Test data files include a "$schema" key for editor validation
  google::protobuf::json::ParseOptions options;
  options.ignore_unknown_fields = true;
  absl::Status status =
      google::protobuf::json::JsonStringToMessage(content, &cgm, options);
  if (!status.ok()) {
    std::ostringstream buf;
    buf << "Could not convert JSON string to protobuf message";
    throw std::runtime_error(buf.str());
  }
  return cgm;
}
