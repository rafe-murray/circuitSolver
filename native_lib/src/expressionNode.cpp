#include "circuit_solver/expressionNode.h"

#include <memory>
#include <ostream>
#include <utility>

BinaryOpNode::BinaryOpNode(ExpressionNodePtr lhs, ExpressionNodePtr rhs,
                           BinaryOpNode::Op op)
    : lhs(lhs), rhs(rhs), op(op) {}

Condition::Condition(circuitsolver::Arena& arena, ExpressionNodePtr lhs,
                     ExpressionNodePtr rhs, Condition::Op op)
    : arena(arena) {
  switch (op) {
    case Condition::Op::LT:
      val = arena.create<BinaryOpNode>(rhs, lhs, BinaryOpNode::Op::SUB);
      includeZero = false;
      break;
    case Condition::Op::LEQ:
      val = arena.create<BinaryOpNode>(rhs, lhs, BinaryOpNode::Op::SUB);
      includeZero = true;
      break;
    case Condition::Op::GEQ:
      val = arena.create<BinaryOpNode>(lhs, rhs, BinaryOpNode::Op::SUB);
      includeZero = true;
      break;
    case Condition::Op::GT:
      val = arena.create<BinaryOpNode>(lhs, rhs, BinaryOpNode::Op::SUB);
      includeZero = false;
      break;
  }
  constraint = arena.create<VariableNode>();
  error = arena.create<BinaryOpNode>(val, constraint, BinaryOpNode::Op::SUB);
}

TernaryOpNode::TernaryOpNode(std::shared_ptr<const Condition> condition,
                             ExpressionNodePtr valIfTrue,
                             ExpressionNodePtr valIfFalse)
    : condition(std::move(condition)),
      valIfTrue(valIfTrue),
      valIfFalse(valIfFalse) {}
UnaryOpNode::UnaryOpNode(ExpressionNodePtr operand, UnaryOpNode::Op op)
    : operand(operand), op(op) {}

VariableNode::VariableNode() : value(1.0), known(false) {}
VariableNode::VariableNode(double value) : value(value), known(true) {}

auto Condition::getError() const -> ExpressionNodePtr { return error; }

auto Condition::getArena() const -> circuitsolver::Arena& { return arena; }

auto Condition::getConstraint() const -> double* { return &constraint->value; }

auto BinaryOpNode::kind() const -> Kind { return Kind::BinaryOp; }

auto TernaryOpNode::kind() const -> Kind { return Kind::TernaryOp; }

auto UnaryOpNode::kind() const -> Kind { return Kind::UnaryOp; }

auto VariableNode::kind() const -> Kind { return Kind::Variable; }

auto BinaryOpNode::serialize(std::ostream& out) const -> std::ostream& {
  out << "(" << lhs;
  switch (op) {
    case BinaryOpNode::Op::MUL:
      out << " * ";
      break;
    case BinaryOpNode::Op::DIV:
      out << " / ";
      break;
    case BinaryOpNode::Op::ADD:
      out << " + ";
      break;
    case BinaryOpNode::Op::SUB:
      out << " - ";
      break;
  }
  out << rhs << ")";
  return out;
}

auto operator<<(std::ostream& out, const Condition& condition)
    -> std::ostream& {
  out << "(" << condition.val << (condition.includeZero ? " >= " : " > ")
      << "0)";
  return out;
}

auto TernaryOpNode::serialize(std::ostream& out) const -> std::ostream& {
  out << "(" << *condition << " ? " << valIfTrue << " : " << valIfFalse << ")";
  return out;
}

auto UnaryOpNode::serialize(std::ostream& out) const -> std::ostream& {
  out << "(";
  switch (op) {
    case UnaryOpNode::Op::EXP:
      out << "e^";
      break;
    case UnaryOpNode::Op::NEG:
      out << "-";
      break;
  }
  out << operand;
  return out;
}

auto VariableNode::serialize(std::ostream& out) const -> std::ostream& {
  if (known) {
    out << value;
  } else {
    out << &value;
  }
  return out;
}

auto operator<<(std::ostream& out, const ExpressionNodePtr& node)
    -> std::ostream& {
  return node->serialize(out);
}
