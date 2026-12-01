#include "circuit_solver/expression.h"

#include <ceres/dynamic_autodiff_cost_function.h>
#include <ceres/loss_function.h>
#include <ceres/problem.h>
#include <ceres/solver.h>
#include <ceres/types.h>
#include <google/protobuf/arena.h>

#include <cassert>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <map>
#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <stdexcept>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "circuit_solver/arena.h"
#include "circuit_solver/cast.h"
#include "circuit_solver/config.h"
#include "circuit_solver/expressionCostFunctor.h"
#include "circuit_solver/expressionNode.h"

// TODO: add a scaling factor for each Expression
// - This way parameters can on the order of 1, which ceres expects
// - Still have accurate calculations
// - Apply the scaling factor when evaluating the Expression given a list of
// `double` parameters
// - We'd apply this manually given what type of answer we expect:
//  - 0.001 for resistors
//  - 1000 for currents
//  - 1 for voltages
//  - 1 by default

using circuitsolver::constants::functionTolerance;
using circuitsolver::constants::huberLossDelta;
using circuitsolver::constants::maxConsecutiveNonMonotonicSteps;
using circuitsolver::constants::maxIterations;

namespace circuitsolver::expression {
Expression::Expression(circuitsolver::Arena& arena)
    : Expression(arena, arena.create<VariableNode>()) {}

Expression::Expression(circuitsolver::Arena& arena, double value)
    : Expression(arena, arena.create<VariableNode>(value)) {}

Expression::Expression(Arena& arena, ExpressionNodePtr root)
    : root(root), arena(arena) {}

auto Expression::getArena() const -> Arena& { return arena; }

auto Expression::operator+(const Expression& rhs) const -> Expression {
  assert(rhs.arena == arena);
  auto* u = dyn_cast<VariableNode>(rhs.root);
  if ((u != nullptr) && u->known && u->value == 0) {
    return {arena, root};
  }

  auto* v = dyn_cast<VariableNode>(root);
  if ((v != nullptr) && v->known && v->value == 0) {
    return {arena, rhs.root};
  }

  if ((v != nullptr) && (u != nullptr) && v->known && u->known) {
    return {arena, u->value + v->value};
  }

  auto* n = dyn_cast<UnaryOpNode>(rhs.root);
  if ((n != nullptr) && n->op == UnaryOpNode::Op::NEG) {
    return {arena, arena.get().create<BinaryOpNode>(root, n->operand,
                                                    BinaryOpNode::Op::SUB)};
  }

  return {arena, arena.get().create<BinaryOpNode>(root, rhs.root,
                                                  BinaryOpNode::Op::ADD)};
}

auto Expression::operator-(const Expression& rhs) const -> Expression {
  assert(rhs.arena == arena);
  auto* u = dyn_cast<VariableNode>(rhs.root);
  if ((u != nullptr) && u->known && u->value == 0) {
    return {arena, root};
  }

  auto* v = dyn_cast<VariableNode>(root);
  if ((v != nullptr) && v->known && v->value == 0) {
    if ((u != nullptr) && u->known) {
      return {arena, -u->value};
    }
    return -Expression(arena, rhs.root);
  }

  if ((v != nullptr) && (u != nullptr) && v->known && u->known) {
    return {arena, v->value - u->value};
  }

  if (root == rhs.root) {
    return {arena, 0.0};
  }

  return {arena, arena.get().create<BinaryOpNode>(root, rhs.root,
                                                  BinaryOpNode::Op::SUB)};
}

auto Expression::operator*(const Expression& rhs) const -> Expression {
  assert(rhs.arena == arena);
  auto* u = dyn_cast<VariableNode>(rhs.root);
  if ((u != nullptr) && u->known) {
    if (u->value == 0) {
      return {arena, rhs.root};
    }
    if (u->value == 1) {
      return {arena, root};
    }
  }

  auto* v = dyn_cast<VariableNode>(root);
  if ((v != nullptr) && v->known) {
    if (v->value == 0) {
      return {arena, root};
    }
    if (v->value == 1) {
      return {arena, rhs.root};
    }
  }

  if ((v != nullptr) && (u != nullptr) && v->known && u->known) {
    return {arena, u->value * v->value};
  }

  return {arena, arena.get().create<BinaryOpNode>(root, rhs.root,
                                                  BinaryOpNode::Op::MUL)};
}

auto Expression::operator/(const Expression& rhs) const -> Expression {
  assert(rhs.arena == arena);
  auto* u = dyn_cast<VariableNode>(rhs.root);
  if ((u != nullptr) && u->known && u->value == 1) {
    return {arena, root};
  }

  auto* v = dyn_cast<VariableNode>(root);

  if ((v != nullptr) && (u != nullptr) && v->known && u->known) {
    return {arena, v->value / u->value};
  }

  if (root == rhs.root) {
    return {arena, 1.0};
  }

  return {arena, arena.get().create<BinaryOpNode>(root, rhs.root,
                                                  BinaryOpNode::Op::DIV)};
}

auto Expression::operator-() const -> Expression {
  auto* v = dyn_cast<VariableNode>(root);
  if ((v != nullptr) && v->known) {
    return {arena, -v->value};
  }
  return {arena, arena.get().create<UnaryOpNode>(root, UnaryOpNode::Op::NEG)};
}

auto Expression::operator+(double rhs) const -> Expression {
  return *this + Expression{arena, rhs};
}

auto Expression::operator-(double rhs) const -> Expression {
  return *this - Expression{arena, rhs};
}

auto Expression::operator*(double rhs) const -> Expression {
  return *this * Expression{arena, rhs};
}

auto Expression::operator/(double rhs) const -> Expression {
  return *this / Expression{arena, rhs};
}

auto operator+(double lhs, const Expression& rhs) -> Expression {
  return Expression{rhs.arena, lhs} + rhs;
}

auto operator-(double lhs, const Expression& rhs) -> Expression {
  return Expression{rhs.arena, lhs} - rhs;
}

auto operator*(double lhs, const Expression& rhs) -> Expression {
  return Expression{rhs.arena, lhs} * rhs;
}

auto operator/(double lhs, const Expression& rhs) -> Expression {
  return Expression{rhs.arena, lhs} / rhs;
}

auto exp(const Expression& arg) -> Expression {
  auto* v = dyn_cast<VariableNode>(arg.root);
  if ((v != nullptr) && v->known) {
    return {arg.arena, std::exp(v->value)};
  }
  return {arg.arena,
          arg.arena.get().create<UnaryOpNode>(arg.root, UnaryOpNode::Op::EXP)};
}

auto Expression::operator==(const Expression& rhs) const -> bool {
  auto* u = dyn_cast<VariableNode>(root);
  auto* v = dyn_cast<VariableNode>(rhs.root);
  // TODO: why has this been implemented this way?
  if ((u != nullptr) && (v != nullptr) && u->known && v->known) {
    return u->value == v->value;
  }
  return root == rhs.root;
}

auto Expression::operator==(double rhs) const -> bool {
  if (!isConstant()) {
    return false;
  }
  return evaluate() == rhs;
}

auto Expression::operator!=(const Expression& rhs) const -> bool {
  return !(*this == rhs);
}

auto Expression::operator=(double rhs) -> Expression& {
  auto* v = dyn_cast<VariableNode>(root);
  if (v != nullptr) {
    v->value = rhs;
    v->known = true;
  } else {
    {
      throw std::invalid_argument(
          "Attempting to assign to an Expression that is "
          "dependent on multiple unknowns");
    }
  }
  return *this;
}

auto Expression::operator+=(const Expression& rhs) -> Expression& {
  *this = *this + rhs;
  return *this;
}

auto Expression::operator-=(const Expression& rhs) -> Expression& {
  *this = *this - rhs;
  return *this;
}

auto Expression::operator<(const Expression& rhs) const -> Condition {
  assert(rhs.arena == arena);
  return {arena, root, rhs.root, Condition::Op::LT};
}
auto Expression::operator<(double rhs) const -> Condition {
  return *this < Expression{arena, rhs};
}

auto Expression::operator<=(const Expression& rhs) const -> Condition {
  assert(rhs.arena == arena);
  return {arena, root, rhs.root, Condition::Op::LEQ};
}
auto Expression::operator<=(double rhs) const -> Condition {
  return *this <= Expression{arena, rhs};
}
auto Expression::operator>(const Expression& rhs) const -> Condition {
  assert(rhs.arena == arena);
  return {arena, root, rhs.root, Condition::Op::GT};
}
auto Expression::operator>(double rhs) const -> Condition {
  return *this > Expression{arena, rhs};
}
auto Expression::operator>=(const Expression& rhs) const -> Condition {
  assert(rhs.arena == arena);
  return {arena, root, rhs.root, Condition::Op::GEQ};
}
auto Expression::operator>=(double rhs) const -> Condition {
  return *this >= Expression{arena, rhs};
}
// Condition Expression::operator!=(Expression rhs) const {
//   return Condition(root, std::move(rhs.root), Condition::Op::NEQ);
// }
// Condition Expression::equals(Expression rhs) const {
//   return Condition(root, std::move(rhs.root), Condition::Op::EQ);
// }
auto Expression::makeConditional(const Condition& condition,
                                 const Expression& valIfTrue,
                                 const Expression& valIfFalse) -> Expression {
  assert(valIfTrue.arena == valIfFalse.arena);
  auto arena = valIfTrue.arena;
  // The ConditionMaps used while solving refer to the condition with shared
  // pointers, so this only puts the condition in the arena
  auto sharedCondition = std::allocate_shared<Condition>(
      std::pmr::polymorphic_allocator<Condition>{&arena.get()}, condition);
  return {arena,
          arena.get().create<TernaryOpNode>(std::move(sharedCondition),
                                            valIfTrue.root, valIfFalse.root)};
}

namespace {
auto nodeIsConstant(const ExpressionNodePtr& node) -> bool {
  if (node->kind() == ExpressionNode::Kind::Variable) {
    auto* variable = dyn_cast<VariableNode>(node);
    if (variable->known) {
      return true;
    }
  }
  return false;
}
}  // namespace

auto Expression::isConstant() const -> bool { return nodeIsConstant(root); }

auto Expression::isLinear(const ConditionMap& conditionMap) const -> bool {
  return circuitsolver::expression::isLinear({*this}, conditionMap);
}

void Expression::setConditionMap(const ConditionMap& conditionMap) {
  this->conditionMap = std::make_shared<ConditionMap>(conditionMap);
}

auto Expression::getUnknowns() -> std::vector<double*> {
  if (unknowns == nullptr) {
    updateInternalState();
  }
  return *unknowns;
}

void Expression::updateInternalState() const {
  map = std::make_shared<ExpressionMap>();
  unknowns = std::make_shared<std::vector<double*>>();

  std::unordered_set<double*> unknownSet{};
  for (const auto& node : nodes()) {
    if (node->kind() == ExpressionNode::Kind::Variable) {
      auto* variable = dyn_cast<VariableNode>(node);
      if (!variable->known) {
        unknownSet.insert(&variable->value);
      }
    }
  }

  unknowns->reserve(unknownSet.size());
  unsigned i = 0;
  // Sorting algorithm is already non-deterministic
  // NOLINTBEGIN(bugprone-nondeterministic-pointer-iteration-order)
  for (auto* unknown : unknownSet) {
    unknowns->push_back(unknown);
    (*map)[unknown] = i;
    i++;
  }
  // NOLINTEND(bugprone-nondeterministic-pointer-iteration-order)
}

auto Expression::getConditions() const
    -> std::unordered_set<std::shared_ptr<const Condition>> {
  auto conditions = std::unordered_set<std::shared_ptr<const Condition>>{};
  for (const auto& node : nodes()) {
    if (node->kind() == ExpressionNode::Kind::TernaryOp) {
      auto* ternOp = dyn_cast<TernaryOpNode>(node);
      conditions.insert(ternOp->condition);
    }
  }
  return conditions;
}

auto Expression::getNumUnknowns() const -> size_t {
  if (unknowns == nullptr) {
    updateInternalState();
  }
  return unknowns->size();
}

auto Expression::getMap() const -> const ExpressionMap& {
  if (map == nullptr) {
    updateInternalState();
  }
  return *map;
}

// ceres::DynamicAutoDiffCostFunction<ExpressionCostFunctor>*
// Expression::getCostFunction() {
//   ExpressionMap map = getMap();
//   auto costFunctor = new ExpressionCostFunctor(root, map);
//   return new ceres::DynamicAutoDiffCostFunction<ExpressionCostFunctor>(
//       costFunctor);
// }

void Expression::addToProblem(ceres::Problem& problem) const {
  addToProblem(problem, defaultConditionMap());
}

void Expression::addToProblem(ceres::Problem& problem,
                              const ConditionMap& conditionMap) const {
  if (map == nullptr) {
    updateInternalState();
  }
  // Ceres takes ownership
  // NOLINTBEGIN(cppcoreguidelines-owning-memory)
  auto* costFunctor =
      new ExpressionCostFunctor(arena.get(), *this, *map, conditionMap);
  auto* costFunction =
      new ceres::DynamicAutoDiffCostFunction<ExpressionCostFunctor>(
          costFunctor);
  // NOLINTEND(cppcoreguidelines-owning-memory)

  for (size_t i = 0; i < unknowns->size(); i++) {
    costFunction->AddParameterBlock(1);
  }
  costFunction->SetNumResiduals(1);

  // NOLINTBEGIN(cppcoreguidelines-owning-memory)
  // Ceres takes ownership
  problem.AddResidualBlock(costFunction, new ceres::HuberLoss(huberLossDelta),
                           *unknowns);
  // NOLINTEND(cppcoreguidelines-owning-memory)
}

void Expression::addConditionToProblem(
    ceres::Problem& problem, const std::shared_ptr<const Condition>& condition,
    const ConditionMap& conditionMap) {
  Expression{condition->getArena(), condition->getError()}.addToProblem(
      problem, conditionMap);
  double* constraint = condition->getConstraint();
  if (conditionMap.at(condition)) {
    problem.SetParameterLowerBound(constraint, 0, 0.0);
  } else {
    problem.SetParameterUpperBound(constraint, 0, 0.0);
  }
}

auto Expression::defaultConditionMap() const -> ConditionMap {
  auto cm = ConditionMap{};
  auto conditions = getConditions();
  for (const auto& condition : conditions) {
    cm[condition] = false;
  }
  return cm;
}

auto Expression::evaluate() const -> double {
  auto parameters = std::vector<double>(getNumUnknowns());
  ExpressionMap map = getMap();
  if (conditionMap == nullptr) {
    conditionMap = std::make_shared<ConditionMap>(defaultConditionMap());
  }
  return evaluate(std::span<const double>{parameters}, map, *conditionMap);
}

auto Expression::evaluateAtCurrentValues(const ConditionMap& conditionMap) const
    -> double {
  const auto& map = getMap();
  auto parameters = std::vector<double>(map.size());
  for (const auto& [unknown, index] : map) {
    parameters[index] = *unknown;
  }
  return evaluate(std::span<const double>{parameters}, map, conditionMap);
}

auto Expression::evaluateCondition(
    const std::shared_ptr<const Condition>& condition,
    const ConditionMap& conditionMap) -> double {
  return Expression{condition->getArena(), condition->val}
      .evaluateAtCurrentValues(conditionMap);
}

auto Expression::getPtrToUnknown() -> double* {
  auto* v = dyn_cast<VariableNode>(root);
  if (v != nullptr) {
    return &v->value;
  }
  return nullptr;
}

void Expression::markKnown() {
  for (const auto& node : nodes()) {
    if (node->kind() == ExpressionNode::Kind::Variable) {
      auto* variable = dyn_cast<VariableNode>(node);
      variable->known = true;
    }
  }
}

auto operator<<(std::ostream& out, const Expression& e) -> std::ostream& {
  out << "(" << static_cast<const void*>(e.root) << ")" << e.root;
  return out;
}

auto getDefaultOptions() -> ceres::Solver::Options {
  ceres::Solver::Options options;

  options.linear_solver_type = ceres::DENSE_QR;
  options.minimizer_type = ceres::TRUST_REGION;
  options.trust_region_strategy_type = ceres::LEVENBERG_MARQUARDT;
  options.function_tolerance = functionTolerance;
  options.gradient_tolerance = 0;   // 1e-6
  options.parameter_tolerance = 0;  // 1e-6
  options.max_num_iterations = maxIterations;
  // options.min_trust_region_radius = 1e-64;
  // NOTE: this parameter is VERY important - results in ~1500x better
  // performance
  options.use_nonmonotonic_steps = true;
  options.max_consecutive_nonmonotonic_steps = maxConsecutiveNonMonotonicSteps;
  return options;
}

auto Kernel::invert(double value) const -> std::optional<double> {
  switch (kind) {
    case Kind::Unknown:
      return value;
    case Kind::Reciprocal:
      // value = 1 / (inner + param)
      if (value == 0) {
        return std::nullopt;
      }
      return inner->invert((1 / value) - param);
    case Kind::Exp:
      // value = exp(param * inner)
      if (value <= 0) {
        return std::nullopt;
      }
      return inner->invert(std::log(value) / param);
  }
  return std::nullopt;
}

namespace {
/// Interns kernels so that structurally equal kernels share a single pointer
class KernelPool {
 public:
  auto unknown(double* value) -> KernelPtr {
    return intern(Kernel::Kind::Unknown, value, nullptr, 0);
  }
  auto reciprocal(const KernelPtr& inner, double shift) -> KernelPtr {
    return intern(Kernel::Kind::Reciprocal, inner->unknown, inner, shift);
  }
  auto exp(const KernelPtr& inner, double scale) -> KernelPtr {
    return intern(Kernel::Kind::Exp, inner->unknown, inner, scale);
  }

 private:
  auto intern(Kernel::Kind kind, double* unknown, const KernelPtr& inner,
              double param) -> KernelPtr {
    auto [it, inserted] =
        kernels.try_emplace(std::tuple{kind, unknown, inner.get(), param});
    if (inserted) {
      it->second = std::make_shared<const Kernel>(Kernel{
          .kind = kind,
          .unknown = unknown,
          .inner = inner,
          .param = param,
      });
    }
    return it->second;
  }

  std::map<std::tuple<Kernel::Kind, double*, const Kernel*, double>, KernelPtr>
      kernels;
};

auto isConstantForm(const LinearForm& form) -> bool {
  return form.coefficients.empty();
}

auto termForm(const KernelPtr& kernel, double coefficient) -> LinearForm {
  return {.coefficients = {{kernel, coefficient}}};
}

auto scaled(LinearForm form, double factor) -> LinearForm {
  if (factor == 0) {
    return {};
  }
  form.constant *= factor;
  for (auto& [kernel, coefficient] : form.coefficients) {
    coefficient *= factor;
  }
  return form;
}

/// @return `lhs + sign * rhs`
auto sum(LinearForm lhs, const LinearForm& rhs, double sign) -> LinearForm {
  lhs.constant += sign * rhs.constant;
  for (const auto& [kernel, coefficient] : rhs.coefficients) {
    auto& total = lhs.coefficients[kernel];
    total += sign * coefficient;
    // Drop cancelled terms so e.g. (x + 1) - x is recognized as constant
    if (total == 0) {
      lhs.coefficients.erase(kernel);
    }
  }
  return lhs;
}

auto product(const LinearForm& lhs, const LinearForm& rhs)
    -> std::optional<LinearForm> {
  if (isConstantForm(lhs)) {
    return scaled(rhs, lhs.constant);
  }
  if (isConstantForm(rhs)) {
    return scaled(lhs, rhs.constant);
  }
  return std::nullopt;
}

/// @return `1 / form`
auto reciprocal(const LinearForm& form, KernelPool& pool)
    -> std::optional<LinearForm> {
  if (isConstantForm(form)) {
    if (form.constant == 0) {
      return std::nullopt;
    }
    return LinearForm{.constant = 1 / form.constant};
  }
  // A denominator of multiple kernels (e.g. 1/(x + y)) is a function of
  // multiple unknowns, so it can't be replaced by a kernel
  if (form.coefficients.size() != 1) {
    return std::nullopt;
  }
  const auto& [kernel, a] = *form.coefficients.begin();
  const double b = form.constant;
  if (b == 0) {
    switch (kernel->kind) {
      case Kernel::Kind::Reciprocal:
        // 1 / (a / (k + s)) = (k + s) / a
        return scaled(
            sum(termForm(kernel->inner, 1), {.constant = kernel->param}, 1),
            1 / a);
      case Kernel::Kind::Exp:
        // 1 / (a * exp(s * k)) = exp(-s * k) / a
        return termForm(pool.exp(kernel->inner, -kernel->param), 1 / a);
      case Kernel::Kind::Unknown:
        break;
    }
  }
  // 1 / (a * k + b) = (1 / a) * 1 / (k + b / a)
  return termForm(pool.reciprocal(kernel, b / a), 1 / a);
}

/// @return `exp(form)`
auto exponential(const LinearForm& form, KernelPool& pool)
    -> std::optional<LinearForm> {
  if (isConstantForm(form)) {
    return LinearForm{.constant = std::exp(form.constant)};
  }
  if (form.coefficients.size() != 1) {
    return std::nullopt;
  }
  const auto& [kernel, a] = *form.coefficients.begin();
  // exp(a * k + b) = exp(b) * exp(a * k)
  return termForm(pool.exp(kernel, a), std::exp(form.constant));
}

/// Computes the LinearForm of `node`. Its children must already be in `forms`
///
/// @return the LinearForm, or std::nullopt if `node` is not an affine function
/// of kernels
auto nodeForm(const ExpressionNodePtr& node,
              const std::unordered_map<ExpressionNodePtr,
                                       std::optional<LinearForm>>& forms,
              const ConditionMap& conditionMap, KernelPool& pool)
    -> std::optional<LinearForm> {
  switch (node->kind()) {
    case ExpressionNode::Kind::BinaryOp: {
      auto* binOp = dyn_cast<BinaryOpNode>(node);
      const auto& lhs = forms.at(binOp->lhs);
      const auto& rhs = forms.at(binOp->rhs);
      if (!lhs || !rhs) {
        return std::nullopt;
      }
      switch (binOp->op) {
        case BinaryOpNode::Op::MUL:
          return product(*lhs, *rhs);
        case BinaryOpNode::Op::DIV: {
          auto inverse = reciprocal(*rhs, pool);
          if (!inverse) {
            return std::nullopt;
          }
          return product(*lhs, *inverse);
        }
        case BinaryOpNode::Op::ADD:
          return sum(*lhs, *rhs, 1);
        case BinaryOpNode::Op::SUB:
          return sum(*lhs, *rhs, -1);
      }
      break;
    }
    case ExpressionNode::Kind::TernaryOp: {
      auto* ternOp = dyn_cast<TernaryOpNode>(node);
      return forms.at(conditionMap.at(ternOp->condition) ? ternOp->valIfTrue
                                                         : ternOp->valIfFalse);
    }
    case ExpressionNode::Kind::UnaryOp: {
      auto* unOp = dyn_cast<UnaryOpNode>(node);
      const auto& operand = forms.at(unOp->operand);
      if (!operand) {
        return std::nullopt;
      }
      switch (unOp->op) {
        case UnaryOpNode::Op::EXP:
          return exponential(*operand, pool);
        case UnaryOpNode::Op::NEG:
          return scaled(*operand, -1);
      }
      break;
    }
    case ExpressionNode::Kind::Variable: {
      auto* variable = dyn_cast<VariableNode>(node);
      if (variable->known) {
        return LinearForm{.constant = variable->value};
      }
      return termForm(pool.unknown(&variable->value), 1);
    }
  }
  return std::nullopt;
}
}  // namespace

auto linearize(const std::vector<Expression>& expressions,
               const ConditionMap& conditionMap)
    -> std::optional<LinearSystem> {
  auto pool = KernelPool{};
  // A node that can't be linearized only matters if it is reachable from a
  // root through the branches selected by `conditionMap`, so failures are
  // recorded rather than returned immediately
  auto forms =
      std::unordered_map<ExpressionNodePtr, std::optional<LinearForm>>{};
  auto system = LinearSystem{};
  system.rows.reserve(expressions.size());
  for (const auto& expression : expressions) {
    for (const auto& node : expression.nodes()) {
      if (!forms.contains(node)) {
        forms[node] = nodeForm(node, forms, conditionMap, pool);
      }
    }
    const auto& form = forms.at(expression.root);
    if (!form) {
      return std::nullopt;
    }
    for (const auto& [kernel, coefficient] : form->coefficients) {
      auto [it, inserted] = system.kernels.try_emplace(kernel->unknown, kernel);
      // Each unknown must be replaced by a single kernel, otherwise e.g.
      // y + 1/y would be treated as two independent unknowns
      if (!inserted && it->second != kernel) {
        return std::nullopt;
      }
    }
    system.rows.push_back(*form);
  }
  return system;
}

auto isLinear(const std::vector<Expression>& expressions,
              const ConditionMap& conditionMap) -> bool {
  return linearize(expressions, conditionMap).has_value();
}
}  // namespace circuitsolver::expression
