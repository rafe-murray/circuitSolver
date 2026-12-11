#include <absl/status/status.h>
#include <google/protobuf/json/json.h>
#include <gtest/gtest.h>

#include <string>

#include "circuit_solver/api.h"
#include "test/utils.h"

namespace {
const int numIterations = 30;
}  // namespace

TEST(LoadTest, LargeCircuit) {
  std::string unsolvedJson;
  ASSERT_TRUE(google::protobuf::json::MessageToJsonString(
                  GetMessageFromJsonFile("002-unsolved.json"), &unsolvedJson)
                  .ok());
  auto solved = GetMessageFromJsonFile("002-solved.json");

  for (int i = 0; i < numIterations; i++) {
    auto result = circuitsolver::solveGraphFromJson(unsolvedJson);
    ASSERT_TRUE(result.has_value());

    proto::CircuitGraph cgm;
    absl::Status status =
        google::protobuf::json::JsonStringToMessage(result.value(), &cgm);
    ASSERT_TRUE(status.ok());
    EXPECT_PRED_FORMAT2(IsEqual, cgm, solved);
  }
}
