#include "constant_folder.hpp"
#include <cstdint>

namespace eta::ir {
// take reference to smart poiter so it can replace da node in da tree
//  we reset, visit, check if anything is folded, swap
void ConstantFolder::fold_child(std::unique_ptr<Expr> &child) {
  replacement_ = nullptr; // clear any previous folding result
  child->accept(*this);
  if (replacement_) { // if visiting produced a simpler node then swap it in,
                      // replace the old child
    child = std::move(replacement_);
  }
}

// EXPRESSION NODES
// do nothing for these. temp and name cannot be simplified so we dgaf
void ConstantFolder::visit(Const &node) {}

//(TEMP _x) do nothing
void ConstantFolder::visit(Temp &node) {}
//(NAME _ok)
void ConstantFolder::visit(Name &node) {}
// MEM(ADD(CONST 6, CONST 7))
//  we get MEM(CONST 13)
// can't fold memory itself, but the inner address may be foldable
//  so just fold the inner address
void ConstantFolder::visit(Mem &node) { fold_child(node.expr_ptr()); }

// i am in hell
// binop is just operation with 2 inputs and there are like, 19 different
// operators
//  get two numbers, do operation, store result
void ConstantFolder::visit(BinOp &node) {
  // fold the children
  // for example:
  // ADD(MUL(CONST 6, CONST 7)) CONST 4) , the MUL has to be folded to CONST 42
  // first
  // then we get ADD(CONST 42, CONST 4)
  fold_child(node.left_ptr());
  fold_child(node.right_ptr());

  // both children must be Const to fold
  auto *lc = dynamic_cast<Const *>(&node.left());
  auto *rc = dynamic_cast<Const *>(&node.right());
  if (!lc || !rc) {

    // Swaps Binop operands so that the constant is always on the right.
    // i can't do auto op = node.op_type() and use op instead for some reason.
    bool commutative
        = (node.op_type() == OpType::ADD || node.op_type() == OpType::MUL
           || node.op_type() == OpType::AND || node.op_type() == OpType::OR
           || node.op_type() == OpType::XOR);

    if (commutative) {
      if (as<Const>(&node.left()) && !as<Const>(&node.right())) {
        // std::cout << "swap" <<std::endl;
        node.swap_left_right();
      }
    }
    return;
  }
  // return without setting replacement_ b/c we could not fold the node

  uint64_t l = lc->value();
  uint64_t r = rc->value();
  uint64_t result;

  switch (node.op_type()) {

    // straightforward
  case OpType::ADD:
    result = l + r;
    break;
  case OpType::SUB:
    result = l - r;
    break;
  case OpType::MUL:
    result = l * r;
    break;
  case OpType::HMUL: {
    // 2^32 *>> 2^32 = 1 because 2^32 * 2^32 = 2^64 and high 64 bit of 2^64 is
    // just 1
    //  In addition, the “high multiplication” operator *>> returns the high 64
    //  bits of
    // the 128-bit product of its operands.
    // https://gcc.gnu.org/onlinedocs/gcc-12.1.0/gcc/_005f_005fint128.html
    //__int128 is a gcc extension that gives 128 bit signed integer

    // cast the left that is uint64_t to int64_t because eta integer is signed
    __int128 sl = static_cast<__int128>(static_cast<int64_t>(l));

    // same shit
    __int128 sr = static_cast<__int128>(static_cast<int64_t>(r));

    // sl*sr is to multiply l and r which are now 128 bit, and gives 128 bit
    // result then cast to __uint128 (we need to fill the shifted spaces with
    // 0), shift right by 64 bits to throw away low 64 bits then we yoink low 64
    // bits
    result = static_cast<uint64_t>(static_cast<__uint128_t>(sl * sr) >> 64);
    break;
  }
  case OpType::DIV: // i think i shouldnt fold these because we shoudl leavei t
                    // to runtime to catch
    if (r == 0) {
      // Keep runtime trap semantics, but make expression non-constant so
      // parent operators are not treated as unfoldable constant BinOps.
      replacement_ = BinOp::make(
          OpType::DIV, Temp::make(temp::Temp::make_error()), Const::make(0));
      return;
    }
    // INT_MIN / -1 is UB in C++; in Eta it wraps to INT_MIN
    if (static_cast<int64_t>(l) == INT64_MIN && static_cast<int64_t>(r) == -1) {
      result = l; // INT_MIN
    } else {
      result = static_cast<uint64_t>(static_cast<int64_t>(l)
                                     / static_cast<int64_t>(r));
    }
    break;
  case OpType::MOD:
    if (r == 0) {
      // Keep runtime trap semantics, but make expression non-constant so
      // parent operators are not treated as unfoldable constant BinOps.
      replacement_ = BinOp::make(
          OpType::MOD, Temp::make(temp::Temp::make_error()), Const::make(0));
      return;
    }
    // INT_MIN % -1 is UB in C++; in Eta the result is 0
    if (static_cast<int64_t>(l) == INT64_MIN && static_cast<int64_t>(r) == -1) {
      result = 0;
    } else {
      result = static_cast<uint64_t>(static_cast<int64_t>(l)
                                     % static_cast<int64_t>(r));
    }
    break;
  case OpType::AND:
    result = l & r;
    break;
  case OpType::OR:
    result = l | r;
    break;
  case OpType::XOR:
    result = l ^ r;
    break;
  case OpType::LSHIFT:
    // Shifting by >= 64 is UB in C++; don't fold
    if (r >= 64)
      return;
    result = l << r;
    break;
  case OpType::RSHIFT:
    if (r >= 64)
      return;
    result = l >> r;
    break;
    // arithmetic rightshift says to preserve sign
    //  therefore first cast to signed int so >> will fill with sign bit unstead
    //  of 0
  case OpType::ARSHIFT:
    if (r >= 64)
      return;
    result = static_cast<uint64_t>(static_cast<int64_t>(l) >> r);
    break;
  case OpType::EQ:
    result = (l == r) ? 1 : 0;
    break;
  case OpType::NEQ: // what the hell is not equals
    result = (l != r) ? 1 : 0;
    break;
  case OpType::LT: // cast to sign so we can compare sign no problem
    result = (static_cast<int64_t>(l) < static_cast<int64_t>(r)) ? 1 : 0;
    break;
  case OpType::ULT: // what the hell is unsigned less than
                    // i guess we dont need to cast and just do ts
    result = (l < r) ? 1 : 0;
    break;
  case OpType::GT:
    result = (static_cast<int64_t>(l) > static_cast<int64_t>(r)) ? 1 : 0;
    break;
  case OpType::LEQ:
    result = (static_cast<int64_t>(l) <= static_cast<int64_t>(r)) ? 1 : 0;
    break;
  case OpType::GEQ:
    result = (static_cast<int64_t>(l) >= static_cast<int64_t>(r)) ? 1 : 0;
    break;
  default:
    return;
  }
  // and then make new Const IR node holding our finalized result

  replacement_ = Const::make(result);
}

// a statement folowed by expression dont do ts
void ConstantFolder::visit(ESeq &node) {} // ts has side effects
// function call as expression and we cannot fold
void ConstantFolder::visit(ECall &node) {}

// STATEMENT NODES

// assingment like dest = source. both sides can contain expressions so just
// fold both
void ConstantFolder::visit(Move &node) {
  fold_child(node.dest_ptr());
  fold_child(node.source_ptr());
}

// conditional branch andthe inside lt might be foldable
//(CJUMP (LT (CONST 3) (CONST 5)) _ltrue _lfalse)
//-> (CJUMP (CONST 1) _ltrue _lfalse)
void ConstantFolder::visit(CJump &node) { fold_child(node.test_ptr()); }

void ConstantFolder::visit(Jump &node) {}   // just goes to label name
void ConstantFolder::visit(Label &node) {}  // just a marker in the code
void ConstantFolder::visit(Return &node) {} // return in ir.hpp has no children
void ConstantFolder::visit(Return2 &node) {
  for (auto &e : node.exprs()) {
    fold_child(e);
  }
}

// list of statements
// just go through each sequence of satetement. not foldable
// so we walk through each statement so we can reach the inner expression
void ConstantFolder::visit(SSeq &node) {
  for (auto &stmt : node.stmts()) {
    stmt->accept(*this);
  }
}
// argument inside a statement function call may be foldable
//  (CALL_STMT 0 (NAME _ok) (ADD (CONST 2) (CONST 3)))
//  -> (CALL_STMT 0 (NAME _ok) (CONST 5))
void ConstantFolder::visit(SCall &node) {
  fold_child(
      node.target_ptr()); // target is function being aclled, e.g. (NAME _ok)
  for (auto &arg : node.args()) { // for each argument we wanna fold each
                                  // ARGUMENT BECAUSE THAT IS FOLDABLE
    fold_child(arg);
  }
}

// top level ndoes

void ConstantFolder::visit(FuncDecl &node) {
  node.body().accept(*this); // just calls visit with correct type
}

void ConstantFolder::visit(Data &node) {}

// caling this starts the whole constant folding thing
void ConstantFolder::visit(CompUnit &node) {
  for (auto &[_, func] : node.functions()) {
    // func is just reference to unique_ptr<FuncDecl>
    func->accept(*this); // just visit the expression inside each statement
  }
}

} // namespace eta::ir