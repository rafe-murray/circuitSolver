#include "circuit_solver/solver.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <expected>
#include <memory>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

#include "circuit_solver/arena.h"
#include "circuit_solver/config.h"
#include "circuit_solver/errors.h"
#include "circuit_solver/expression.h"
#include "circuit_solver/expressionNode.h"

using circuitsolver::Arena;
using circuitsolver::constants::solutionCostThreshold;
using circuitsolver::errors::Error;
using circuitsolver::errors::ErrorType;
using circuitsolver::expression::Expression;
using circuitsolver::solver::HybridPartitionSolver;
using circuitsolver::solver::LinearPartitionSolver;
using circuitsolver::solver::PartitionSolver;
using circuitsolver::solver::Solution;
using circuitsolver::solver::Solver;

namespace {
/// Returns a solution with the next cost for each partition, or fails the
/// partition if that cost is `std::nullopt`
class FakePartitionSolver : public PartitionSolver {
 public:
  explicit FakePartitionSolver(std::vector<std::optional<double>> costs)
      : costs(std::move(costs)) {}

  auto Solve(
      const std::vector<Expression>& expressions,
      std::unordered_map<std::shared_ptr<const Condition>, bool> conditionMap)
      -> std::expected<Solution, Error> override {
    auto cost = costs.at(nextPartition++);
    if (!cost.has_value()) {
      return std::unexpected{
          Error{ErrorType::NoSolution, "Partition failed"},
      };
    }
    return Solution{expressions, std::move(conditionMap), *cost};
  }

 private:
  std::vector<std::optional<double>> costs;
  size_t nextPartition = 0;
};

/// Counts how many partitions it is asked to solve
class CountingPartitionSolver : public PartitionSolver {
 public:
  explicit CountingPartitionSolver(int& calls) : calls(calls) {}

  auto Solve(
      const std::vector<Expression>& expressions,
      std::unordered_map<std::shared_ptr<const Condition>, bool> conditionMap)
      -> std::expected<Solution, Error> override {
    calls++;
    return Solution{expressions, std::move(conditionMap), 0};
  }

 private:
  int& calls;
};

/// Solves `expressions` with a HybridPartitionSolver
///
/// @return the number of calls to the linear and non-linear solvers
auto countHybridCalls(const std::vector<Expression>& expressions)
    -> std::pair<int, int> {
  auto linearCalls = 0;
  auto nonLinearCalls = 0;
  auto solver = Solver{std::make_unique<HybridPartitionSolver>(
      std::make_unique<CountingPartitionSolver>(linearCalls),
      std::make_unique<CountingPartitionSolver>(nonLinearCalls))};
  EXPECT_TRUE(solver.Solve(expressions));
  return {linearCalls, nonLinearCalls};
}

/// Fails every partition with an error of `type`
class FailingPartitionSolver : public PartitionSolver {
 public:
  explicit FailingPartitionSolver(ErrorType type) : type(type) {}

  auto Solve(const std::vector<Expression>& /*expressions*/,
             std::unordered_map<std::shared_ptr<const Condition>,
                                bool> /*conditionMap*/)
      -> std::expected<Solution, Error> override {
    return std::unexpected{Error{type, "Partition failed"}};
  }

 private:
  ErrorType type;
};

/// Solves an expression with two conditions, which has four partitions
auto solveWithCosts(Arena& arena, std::vector<std::optional<double>> costs)
    -> std::expected<Solution, Error> {
  auto x = Expression{arena};
  auto y = Expression{arena};
  auto expression =
      Expression::makeConditional(x > Expression(arena, 0.0), x, y) +
      Expression::makeConditional(y > Expression(arena, 0.0), y, x);
  auto solver = Solver{std::make_unique<FakePartitionSolver>(std::move(costs))};
  return solver.Solve({expression});
}
}  // namespace

TEST(SolverTest, ChoosesLowestCostSolution) {
  Arena arena;
  auto result = solveWithCosts(arena, {1e-10, 1e-12, 1e-11, 1.0});
  ASSERT_TRUE(result) << result.error().message();
  EXPECT_EQ(result->getCost(), 1e-12);
}

TEST(SolverTest, SkipsFailedPartitions) {
  Arena arena;
  auto result =
      solveWithCosts(arena, {std::nullopt, std::nullopt, 1e-12, 1e-10});
  ASSERT_TRUE(result) << result.error().message();
  EXPECT_EQ(result->getCost(), 1e-12);
}

TEST(SolverTest, NoSolutionWhenAllPartitionsFail) {
  Arena arena;
  auto result = solveWithCosts(
      arena, {std::nullopt, std::nullopt, std::nullopt, std::nullopt});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().type(), ErrorType::NoSolution);
}

TEST(SolverTest, NoSolutionWhenBestCostExceedsThreshold) {
  Arena arena;
  auto cost = solutionCostThreshold * 2;
  auto result = solveWithCosts(arena, {cost, cost * 2, std::nullopt, cost * 3});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().type(), ErrorType::NoSolution);
}

TEST(LinearPartitionSolverTest, SolvesLinearSystem) {
  Arena arena;
  auto x = Expression{arena};
  auto y = Expression{arena};
  auto result = LinearPartitionSolver{}.Solve({x + y - 3, x - y - 1}, {});
  ASSERT_TRUE(result) << result.error().message();
  EXPECT_LT(result->getCost(), solutionCostThreshold);
  EXPECT_DOUBLE_EQ(*x.getPtrToUnknown(), 2);
  EXPECT_DOUBLE_EQ(*y.getPtrToUnknown(), 1);
}

TEST(LinearPartitionSolverTest, SolvesSubstitutedSubexpressions) {
  Arena arena;
  auto x = Expression{arena};
  auto y = Expression{arena};
  auto z = Expression{arena};
  auto one = Expression{arena, 1.0};
  // 1/(1 + 1/y) and exp(z) are each replaced with a single unknown
  auto result = LinearPartitionSolver{}.Solve(
      {x + one / (one + one / y) - 3, x - Expression(arena, 2.5),
       circuitsolver::expression::exp(z) * 2 + x - 4.5},
      {});
  ASSERT_TRUE(result) << result.error().message();
  EXPECT_LT(result->getCost(), solutionCostThreshold);
  EXPECT_DOUBLE_EQ(*x.getPtrToUnknown(), 2.5);
  // 1/(1 + 1/y) = 0.5
  EXPECT_NEAR(*y.getPtrToUnknown(), 1, 1e-12);
  // exp(z) = 1
  EXPECT_NEAR(*z.getPtrToUnknown(), 0, 1e-12);
}

TEST(LinearPartitionSolverTest, RejectsNonLinearSystem) {
  Arena arena;
  auto x = Expression{arena};
  auto y = Expression{arena};
  auto result = LinearPartitionSolver{}.Solve({x * y - 1, x - 1}, {});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().type(), ErrorType::InvalidInput);
}

TEST(LinearPartitionSolverTest, RejectsUnderdeterminedSystem) {
  Arena arena;
  auto x = Expression{arena};
  auto y = Expression{arena};
  auto result = LinearPartitionSolver{}.Solve({x + y - 1}, {});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().type(), ErrorType::UnderdeterminedSystem);
}

TEST(LinearPartitionSolverTest, RejectsKernelValueOutsideRange) {
  Arena arena;
  auto x = Expression{arena};
  // exp(x) = -1 has no solution
  auto result = LinearPartitionSolver{}.Solve(
      {circuitsolver::expression::exp(x) + 1}, {});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().type(), ErrorType::NoSolution);
}

TEST(LinearPartitionSolverTest, SolverChoosesConsistentPartition) {
  Arena arena;
  auto x = Expression{arena};
  // x > 0 gives x = 2. x <= 0 gives x = 3, which contradicts its partition
  auto expression =
      Expression::makeConditional(x > Expression(arena, 0.0), x - 2, x - 3);
  auto solver = Solver{std::make_unique<LinearPartitionSolver>()};
  auto result = solver.Solve({expression});
  ASSERT_TRUE(result) << result.error().message();
  result->apply();
  EXPECT_DOUBLE_EQ(*x.getPtrToUnknown(), 2);
}

TEST(HybridPartitionSolverTest, UsesLinearSolverForLinearPartitions) {
  Arena arena;
  auto x = Expression{arena};
  auto y = Expression{arena};
  EXPECT_EQ(countHybridCalls({x + y - 3, x - y - 1}), std::pair(1, 0));
}

TEST(HybridPartitionSolverTest, UsesNonLinearSolverForNonLinearPartitions) {
  Arena arena;
  auto x = Expression{arena};
  auto y = Expression{arena};
  EXPECT_EQ(countHybridCalls({x * y - 2, x - 1}), std::pair(0, 1));
}

TEST(HybridPartitionSolverTest, ChoosesSolverPerPartition) {
  Arena arena;
  auto x = Expression{arena};
  auto y = Expression{arena};
  // Linear when x > 0, non-linear otherwise
  auto expression =
      Expression::makeConditional(x > Expression(arena, 0.0), x - 2, x * y - 2);
  EXPECT_EQ(countHybridCalls({expression, y - 1}), std::pair(1, 1));
}

TEST(SolverTest, ReportsUnderdeterminedSystemWhenNoPartitionIsSolved) {
  Arena arena;
  auto x = Expression{arena};
  auto solver = Solver{std::make_unique<FailingPartitionSolver>(
      ErrorType::UnderdeterminedSystem)};
  auto result = solver.Solve({x});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().type(), ErrorType::UnderdeterminedSystem);
}

TEST(SolverTest, ReportsUnderdeterminedLinearSystem) {
  Arena arena;
  auto x = Expression{arena};
  auto y = Expression{arena};
  auto result = Solver{}.Solve({x + y - 1});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().type(), ErrorType::UnderdeterminedSystem);
}
