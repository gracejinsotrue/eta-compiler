#include "tiler.hpp"
#include "tile.hpp"

namespace eta::codegen {
using namespace eta::ir;
using enum PhysicalReg;

/* Note: you need to order pattern matches from complex to simple. */
temp::Temp Tiler::munchExpr(ir::Expr *e) {
  Expr *e1 = nullptr;
  Expr *e2 = nullptr;
  Const *c1 = nullptr;
  Const *c2 = nullptr;
  Temp *t = nullptr;

  // -------------------
  // | Mem expressions |
  // -------------------
  // note: scale can only be 1,2,4,8.
  //[e1 + (e2 * i) + j]
  if (match(e, mem(binop(OpType::ADD,
                         binop(OpType::ADD, expr(e1),
                               binop(OpType::MUL, expr(e2), const_(c1))),
                         const_(c2))))
      || match(e, mem(binop(OpType::ADD,
                            binop(OpType::ADD,
                                  binop(OpType::MUL, expr(e2), const_(c1)),
                                  expr(e1)),
                            const_(c2))))
      || match(e, mem(binop(OpType::ADD, expr(e1),
                            binop(OpType::ADD,
                                  binop(OpType::MUL, expr(e2), const_(c1)),
                                  const_(c2)))))
      || match(e,
               mem(binop(OpType::ADD, binop(OpType::MUL, expr(e2), const_(c1)),
                         binop(OpType::ADD, expr(e1), const_(c2)))))) {
    int64_t s = c1->value();
    if (s == 1 || s == 2 || s == 4 || s == 8) {
      temp::Temp base_reg = munchExpr(e1);
      temp::Temp index_reg = munchExpr(e2);
      temp::Temp dest_reg = temp::Temp::make();
      // AsmInstr(OpCode::MOV, {reg(dst)}, {mem(base, index, scale, disp)})
      emit(AsmInstr(
          OpCode::MOV, {reg(dest_reg)},
          {mem(base_reg, index_reg, static_cast<uint8_t>(s), c2->value())}));

      return dest_reg;
    }
  }

  // [e1 * c1 + c2]
  if (match(e, mem(binop(OpType::ADD, binop(OpType::MUL, expr(e1), const_(c1)),
                         const_(c2))))) {
    int64_t s = c1->value();
    if (s == 2 || s == 4 || s == 8) { // NOT 1 — no base+scale=1 without base
      auto r = munchExpr(e1);
      auto dest = temp::Temp::make();
      emit(AsmInstr(OpCode::MOV, {reg(dest)},
                    {mem(std::nullopt, r, s, c2->value())}));
      return dest;
    }
  }

  // [e1 + e2*c]
  if (match(e, mem(binop(OpType::ADD, expr(e1),
                         binop(OpType::MUL, expr(e2), const_(c1)))))
      || match(e,
               mem(binop(OpType::ADD, binop(OpType::MUL, expr(e2), const_(c1)),
                         expr(e1))))) {
    int64_t s = c1->value();
    if (s == 1 || s == 2 || s == 4 || s == 8) {
      auto b1 = munchExpr(e1);
      auto b2 = munchExpr(e2);
      auto r = temp::Temp::make();
      emit(AsmInstr(OpCode::MOV, {reg(r)},
                    {mem(b1, b2, static_cast<uint8_t>(s), 0)}));
      return r;
    }
  }

  // [e + i]
  if (match(e, mem(binop(OpType::ADD, expr(e1), const_(c1))))
      || match(e, mem(binop(OpType::ADD, const_(c1), expr(e1))))) {
    auto base_reg = munchExpr(e1);
    auto dest_reg = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest_reg)},
                  {mem(base_reg, std::nullopt, 1, c1->value())}));
    return dest_reg;
  }

  // [i + e] -- redundant
  // if (match(e, mem(binop(OpType::ADD, const_(c1), expr(e1))))) {
  //   auto base_reg = munchExpr(e1);
  //   auto dest_reg = temp::Temp::make();
  //   emit(AsmInstr(OpCode::MOV, {reg(dest_reg)}, {mem(base_reg,
  //   c1->value())})); return dest_reg;
  // }

  // [i]
  if (match(e, mem(const_(c1)))) {
    int64_t absolute_address = c1->value();
    auto dest_reg = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest_reg)},
                  {mem(std::nullopt, std::nullopt, 1, absolute_address)}));
    return dest_reg;
  }

  // [e]
  if (match(e, mem(expr(e1)))) {
    auto base_reg = munchExpr(e1);
    auto dest_reg = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest_reg)},
                  {mem(base_reg, std::nullopt, 1, 0)}));
    return dest_reg;
  }

  // -------------
  // | Additions |
  // -------------

  //  e1 + c1 * e2 + c2 = lea t [t1 + t2 * c1 + c2]
  if (match(e, (binop(OpType::ADD,
                      binop(OpType::ADD, expr(e1),
                            binop(OpType::MUL, expr(e2), const_(c1))),
                      const_(c2))))
      || match(e,
               (binop(OpType::ADD,
                      binop(OpType::ADD,
                            binop(OpType::MUL, expr(e2), const_(c1)), expr(e1)),
                      const_(c2))))
      || match(
          e, (binop(OpType::ADD, expr(e1),
                    binop(OpType::ADD, binop(OpType::MUL, expr(e2), const_(c1)),
                          const_(c2)))))
      || match(e, (binop(OpType::ADD, binop(OpType::MUL, expr(e2), const_(c1)),
                         binop(OpType::ADD, expr(e1), const_(c2)))))) {
    int64_t s = c2->value();
    if (s == 1 || s == 2 || s == 4 || s == 8) {
      auto b1 = munchExpr(e1);
      auto b2 = munchExpr(e2);
      auto r = temp::Temp::make();
      // Emit: LEA r, [b1 + b2 * s + c1]
      emit(AsmInstr(OpCode::LEA, {reg(r)},
                    {mem(b1, b2, static_cast<uint8_t>(s), c1->value())}));
      return r;
    }
  }

  // e + c
  if (match(e, binop(OpType::ADD, expr(e1), const_(c1)))) {
    auto base_reg = munchExpr(e1);
    auto dest_reg = temp::Temp::make();
    emit(AsmInstr(OpCode::LEA, {reg(dest_reg)},
                  {mem(base_reg, std::nullopt, 1, c1->value())}));
    return dest_reg;
  }

  // e1 + e2 -- most general case.
  if (match(e, binop(OpType::ADD, expr(e1), expr(e2)))) {
    auto b1 = munchExpr(e1);
    auto b2 = munchExpr(e2);
    auto dest_reg = temp::Temp::make();
    emit(AsmInstr(OpCode::LEA, {reg(dest_reg)}, {mem(b1, b2, 1, 0)}));
    return dest_reg;
  }

  // ---------------
  // | Subtraction |
  // ---------------

  // e1 - c;
  if (match(e, binop(OpType::SUB, expr(e1), const_(c1)))) {
    auto t1 = munchExpr(e1);
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(t1)}));
    emit(AsmInstr(OpCode::SUB, {reg(dest)}, {imm(c1->value())}));
    return dest;
  }

  // e1 - e2
  if (match(e, binop(OpType::SUB, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(t1)}));
    emit(AsmInstr(OpCode::SUB, {reg(dest)}, {reg(t2)}));
    return dest;
  }

  // ------------------
  // | Multiplication |
  // ------------------

  // e1 * c
  if (match(e, binop(OpType::MUL, expr(e1), const_(c1)))) {
    auto t1 = munchExpr(e1);
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::IMUL, {reg(dest)}, {reg(t1), imm(c1->value())}));
    return dest;
  }

  // e1 * e2
  if (match(e, binop(OpType::MUL, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(t1)}));
    emit(AsmInstr(OpCode::IMUL, {reg(dest)}, {reg(t2)}));
    return dest;
  }

  // ----------------------
  // | Logical Operations |
  // ----------------------

  // e1 & e2
  if (match(e, binop(OpType::AND, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(t1)}));
    emit(AsmInstr(OpCode::AND, {reg(dest)}, {reg(t2)}));
    return dest;
  }

  // e1 | e2
  if (match(e, binop(OpType::OR, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(t1)}));
    emit(AsmInstr(OpCode::OR, {reg(dest)}, {reg(t2)}));
    return dest;
  }

  // e1 ^ e2
  if (match(e, binop(OpType::XOR, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(t1)}));
    emit(AsmInstr(OpCode::XOR, {reg(dest)}, {reg(t2)}));
    return dest;
  }

  // e1 *>> e2
  if (match(e, binop(OpType::HMUL, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    emit(AsmInstr(OpCode::MOV, {reg(PhysicalReg::rax)}, {reg(t1)}));
    emit(AsmInstr(OpCode::IMUL, {}, {reg(t2)})); // rdx:rax = rax * t2
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(PhysicalReg::rdx)}));
    return dest;
  }
  // shifts
  // shifts require low byte of rcx.
  // the allocator needs to know that rcx gets clobbored

  // e1 << e2
  if (match(e, binop(OpType::LSHIFT, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(t1)}));
    emit(AsmInstr(OpCode::MOV, {reg(rcx)}, {reg(t2)}));
    emit(AsmInstr(OpCode::SHL, {reg(dest)}, {reg(rcx)}));
    return dest;
  }

  // e1 >> e2 logical
  if (match(e, binop(OpType::RSHIFT, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(t1)}));
    emit(AsmInstr(OpCode::MOV, {reg(rcx)}, {reg(t2)}));
    emit(AsmInstr(OpCode::SHR, {reg(dest)}, {reg(rcx)}));
    return dest;
  }

  // e1 >> e2 arithmetic
  if (match(e, binop(OpType::ARSHIFT, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(t1)}));
    emit(AsmInstr(OpCode::MOV, {reg(rcx)}, {reg(t2)}));
    emit(AsmInstr(OpCode::SAR, {reg(dest)}, {reg(rcx)}));
    return dest;
  }

  // DIV
  // e1 / e2
  if (match(e, binop(OpType::DIV, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    emit(AsmInstr(OpCode::MOV, {reg(rax)}, {reg(t1)}));
    emit(AsmInstr(OpCode::CQO, {}));
    emit(AsmInstr(OpCode::IDIV, {}, {reg(t2)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // MOD
  // e1%e2

  if (match(e, binop(OpType::MOD, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    emit(AsmInstr(OpCode::MOV, {reg(rax)}, {reg(t1)}));
    emit(AsmInstr(OpCode::CQO, {}));
    emit(AsmInstr(OpCode::IDIV, {}, {reg(t2)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest)}, {reg(rdx)}));
    return dest;
  }

  // ----------------------
  // | Comparisons
  // ----------------------

  // EQ
  // temp := SRC1 − SignExtend(SRC2);
  // e1 == c

  // cmp accepts immediate on the right side so skip loading constant into
  // register

  if (match(e, binop(OpType::EQ, expr(e1), const_(c1)))) {
    auto t1 = munchExpr(e1);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {imm(c1->value())}));
    emit(AsmInstr(OpCode::SETE, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // e1==e2
  if (match(e, binop(OpType::EQ, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {reg(t2)}));
    emit(AsmInstr(OpCode::SETE, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // NEQ
  // same as eq but opposite bit of the same flag

  // e1 != c
  if (match(e, binop(OpType::NEQ, expr(e1), const_(c1)))) {
    auto t1 = munchExpr(e1);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {imm(c1->value())}));
    emit(AsmInstr(OpCode::SETNE, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // e1 != e2
  if (match(e, binop(OpType::NEQ, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {reg(t2)}));
    emit(AsmInstr(OpCode::SETNE, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // LT
  // e1 < c

  if (match(e, binop(OpType::LT, expr(e1), const_(c1)))) {
    auto t1 = munchExpr(e1);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {imm(c1->value())}));
    emit(AsmInstr(OpCode::SETL, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // GT
  //  e1> c

  if (match(e, binop(OpType::GT, expr(e1), const_(c1)))) {
    auto t1 = munchExpr(e1);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {imm(c1->value())}));
    emit(AsmInstr(OpCode::SETG, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // e1>e2

  if (match(e, binop(OpType::GT, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {reg(t2)}));
    emit(AsmInstr(OpCode::SETG, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // LEQ
  //  e1 <= c
  if (match(e, binop(OpType::LEQ, expr(e1), const_(c1)))) {
    auto t1 = munchExpr(e1);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {imm(c1->value())}));
    emit(AsmInstr(OpCode::SETLE, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // e1 <= e2
  if (match(e, binop(OpType::LEQ, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {reg(t2)}));
    emit(AsmInstr(OpCode::SETLE, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // GEQ:

  // e1 >= c
  if (match(e, binop(OpType::GEQ, expr(e1), const_(c1)))) {
    auto t1 = munchExpr(e1);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {imm(c1->value())}));
    emit(AsmInstr(OpCode::SETGE, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // e1 >= e2
  if (match(e, binop(OpType::GEQ, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {reg(t2)}));
    emit(AsmInstr(OpCode::SETGE, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // ULT
  // e1 <u c
  if (match(e, binop(OpType::ULT, expr(e1), const_(c1)))) {
    auto t1 = munchExpr(e1);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {imm(c1->value())}));
    emit(AsmInstr(OpCode::SETB, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }

  // e1 <u e2
  if (match(e, binop(OpType::ULT, expr(e1), expr(e2)))) {
    auto t1 = munchExpr(e1);
    auto t2 = munchExpr(e2);
    emit(AsmInstr(OpCode::CMP, {reg(t1)}, {reg(t2)}));
    emit(AsmInstr(OpCode::SETB, {reg(rax)}));
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::MOVZX, {reg(dest)}, {reg(rax)}));
    return dest;
  }
  // NAME(1) to load address of a label such as a string literal in .data
  // segment
  ir::Name *n = nullptr;
  if (match(e, name(n))) {
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::LEA, {reg(dest)}, {LabelOper{n->name()}}));
    return dest;
  }

  // Base cases (for completeness)
  if (match(e, temp(t))) {
    return t->value();
  }

  // c
  if (match(e, const_(c1))) {
    auto dest_reg = temp::Temp::make();
    emit(AsmInstr(OpCode::MOV, {reg(dest_reg)}, {imm(c1->value())}));
    return dest_reg;
  }

  ir::Name* n1;
  if (match(e, name(n1))) {
    auto dest = temp::Temp::make();
    emit(AsmInstr(OpCode::LEA, {reg(dest)}, {MemOper{std::nullopt, std::nullopt, 1, 0, n1->name()}}));
    return dest;
  }

  throw std::runtime_error("No tile matched!");
}

// ----------------------Munch
// Statements----------------------------------------------------------------

// TODO: add more tiles.
void Tiler::munchStmt(Stmt *s) {
  Expr *dest_expr = nullptr;
  Expr *src_expr = nullptr;
  Temp *t = nullptr;
  Temp *t2 = nullptr;

  // View-shift (translate mov t _ARG)
  if (match(s, move(temp(t), temp(t2)))) {
    if (t2->value().kind == temp::Temp::Kind::ARG) {
      int arg_num = t2->value().idx;
      Location loc = current_frame_->get_arg_location(arg_num);
      if (auto *reg_alt = std::get_if<RegType>(&loc)) {
        emit(AsmInstr(OpCode::MOV, {reg(t->value())}, {reg(*reg_alt)}));
      } else if (auto *mem = std::get_if<MemOper>(&loc)) {
        emit(AsmInstr(OpCode::MOV, {reg(t->value())}, {*mem}));
      }
    }
    return;
  }

  // 1. REGISTER STORE (Move to Temp)
  // Matches: MOVE(TEMP(t), e)
  if (match(s, move(temp(t), expr(src_expr)))) {
    temp::Temp src_reg = munchExpr(src_expr);
    // We don't allocate a new temp here, we write directly to the target Temp!
    emit(AsmInstr(OpCode::MOV, {reg(t->value())}, {reg(src_reg)}));
    return;
  }

  // 2. MEMORY STORE
  // Matches: MOVE(MEM(dest_expr), src_expr)
  if (match(s, move(mem(expr(dest_expr)), expr(src_expr)))) {
    temp::Temp addr_reg = munchExpr(dest_expr);
    temp::Temp val_reg = munchExpr(src_expr);
    // Emits: MOV [addr_reg], val_reg
    emit(AsmInstr(OpCode::MOV, {mem(addr_reg, std::nullopt, 1, 0)},
                  {reg(val_reg)}));
    return;
  }

  // 3. UNCONDITIONAL JUMP
  // Matches: JUMP(l)
  // Assuming you have a jump/name matcher. (e.g. JUMP(NAME("label")))
  ir::Name *target_label = nullptr;
  if (match(s, jump(name(target_label)))) {
    emit(AsmInstr(OpCode::JMP, {}, {LabelOper{target_label->name()}}));
    return;
  }

  // 4. CONDITIONAL JUMP (CJump)
  // Matches: CJUMP(op, left, right, true_label, false_label)
  // x86-64 requires a CMP instruction followed by a Jump-if-Condition
  ir::CJump *cjump = nullptr;
  if (auto *cj = as<ir::CJump>(s)) {
    // 1. Evaluate the boolean expression into a register
    temp::Temp cond_reg = munchExpr(cj->test_ptr().get());

    // 2. TEST the register against itself.
    // If cond_reg is 0, the Zero Flag (ZF) is set to 1.
    // If cond_reg is 1, the Zero Flag (ZF) is set to 0.
    emit(AsmInstr(OpCode::TEST, {reg(cond_reg)}, {reg(cond_reg)}));

    // 3. Jump to the true label if it is NOT zero (JNE)
    emit(AsmInstr(OpCode::JNE, {}, {LabelOper{cj->label_t().name}}));

    // 4. Jump to the false label
    // (Note: If your IR canonicalizer guarantees the false label
    // is the very next instruction, you can omit this JMP!)
    // TODO: emit(AsmInstr(OpCode::JMP, {}, {}, cj->label_f()));

    return;
  }

  // 5. LABEL DECLARATION
  // Matches: LABEL(l)
  if (auto *lbl = as<ir::Label>(s)) {
    // Assuming your Instruction variant supports raw Labels
    emit(AsmLabel{lbl->name()});
    return;
  }

  // SCALL

  // 6. FUNCTION CALL
  if (auto *call = as<ir::SCall>(s)) {
    auto &args = call->args();
    size_t n_args = args.size();
    size_t m = call->n_rets();

    // Inform the Frame.
    size_t base = (m > 2) ? 5 : 6;
    current_frame_->num_extra_args = (n_args > base) ? (n_args - base) : 0;
    current_frame_->num_extra_returns = (m > 2) ? (m - 2) : 0;

    // Emit instructions for argument expressions.
    std::vector<temp::Temp> arg_temps;
    for (size_t i = 0; i < n_args; i++) {
      arg_temps.push_back(munchExpr(args[i].get()));
    }

    // Reserve spaces for callee to store surplus return values.
    // Note that rdi is sacrificed to have reference to this space.
    bool multi_ret = (m > 2);
    if (multi_ret) {
      emit(AsmInstr(OpCode::SUB, {reg(rsp)},
                    {imm(static_cast<int64_t>(8 * (m - 2)))}));
      emit(AsmInstr(OpCode::MOV, {reg(rdi)}, {reg(rsp)}));
    }

    size_t max_reg = multi_ret ? 5 : 6;
    size_t n_reg_args = std::min(n_args, max_reg);
    size_t n_stack_args = (n_args > max_reg) ? n_args - max_reg : 0;

    // align stack and push stack arg
    // T [ tn, en]
    // also stack pointer must always be 16 byte aligned
    bool padding = (n_stack_args % 2 != 0);
    if (padding) {
      emit(AsmInstr(OpCode::SUB, {reg(rsp)}, {imm(8)})); // padding
    }
    // push tn
    // stack must be pushed in reverse order
    for (size_t i = n_args; i > max_reg; i--) {
      emit(AsmInstr(OpCode::PUSH, {}, {reg(arg_temps[i - 1])}));
    }

    // mov r9, t6
    //...
    // mov rdi, t2
    // mov rsi, t1
    // call f
    // move register args into rdi, rsi, rdx, rcx, r8, r9
    for (size_t i = 0; i < n_reg_args; i++) {
      size_t reg_idx = multi_ret ? (i + 1) : i;
      emit(AsmInstr(OpCode::MOV, {reg(Frame::arg_reg(reg_idx))},
                    {reg(arg_temps[i])}));
    }

    // emit call
    auto *target_name = as<ir::Name>(&call->target());
    emit(AsmInstr(OpCode::CALL, {}, {LabelOper{target_name->name()}}));

    // MOV RV1, rax
    // MOV RV2, rdx
    // add rsp, 8*(n-6)

    // mov RV1, rax
    // mov RV2, rdx
    // pop RV3
    //...
    // pop RVm

    size_t clean = (n_stack_args + (padding ? 1 : 0)) * 8;
    if (clean > 0) {
      emit(AsmInstr(OpCode::ADD, {reg(rsp)},
                    {imm(static_cast<int64_t>(clean))}));
    }

    if (m >= 1) {
      emit(AsmInstr(OpCode::MOV, {reg(temp::Temp::make_rv(1))}, {reg(rax)}));
    }
    if (m >= 2) {
      emit(AsmInstr(OpCode::MOV, {reg(temp::Temp::make_rv(2))}, {reg(rdx)}));
    }

    // pop extra return values for m > 2
    for (size_t i = 3; i <= m; i++) {
      emit(AsmInstr(OpCode::POP, {reg(temp::Temp::make_rv(i))}));
    }

    return;
  }
  // RETURN w/ no values
  if (auto *ret = as<ir::Return>(s)) {
    return;
  }

  // RETURN w/ values
  if (auto *ret = as<ir::Return2>(s)) {
    auto &exprs = ret->exprs();

    if (exprs.size() >= 1) {
      auto t1 = munchExpr(exprs[0].get());
      emit(AsmInstr(OpCode::MOV, {reg(rax)}, {reg(t1)}));
    }
    if (exprs.size() >= 2) {
      auto t2 = munchExpr(exprs[1].get());
      emit(AsmInstr(OpCode::MOV, {reg(rdx)}, {reg(t2)}));
    }

    emit(AsmInstr(OpCode::LEAVE, {}));
    emit(AsmInstr(OpCode::RET, {}));
    return;
  }

  throw std::runtime_error("Munch failed: Unrecognized Statement!"
                           + s->to_string());
}

std::vector<Instruction>
Tiler::munch(const std::vector<std::unique_ptr<ir::Stmt>> &stmts) {
  if (current_frame_ == nullptr)
    throw std::runtime_error("Tiler has nullptr for current_frame_ field. ");
  for (const auto &stmt : stmts) {
    munchStmt(stmt.get());
  }
  return std::move(ilist_);
}

std::unique_ptr<codegen::AsmUnit> Tiler::tile(ir::CompUnit &comp) {
  auto root = std::make_unique<codegen::AsmUnit>();

  for (auto &[name, val] : comp.data()) {
    root->data.push_back({val.name(), val.data()});
  };

  for (auto &[og_name, decl] : comp.functions()) {
    auto &body = decl->body();
    auto *seq = dynamic_cast<eta::ir::SSeq *>(&body);
    std::vector<std::unique_ptr<eta::ir::Stmt>> &linear_stmts = seq->stmts();
    Frame f = {decl->name()};
    current_frame_ = &f;
    auto ilist = munch(linear_stmts);
    codegen::AsmFunction func
        = {.frame = *current_frame_, .instrs = std::move(ilist)};
    // std::cout << decl->name() << std::endl;
    root->functions.push_back(std::move(func));
  }

  return root;
}

} // namespace eta::codegen