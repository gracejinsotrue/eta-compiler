#include "reg_alloc.hpp"
#include <cassert>
#include <variant>

namespace eta::codegen {

bool TrivialRegAlloc::is_abstract(const std::string &name) const {
  return !name.empty() && !frame_->is_real_register(name);
}

MemOper TrivialRegAlloc::get_slot(const std::string &name) {
  auto it = slot_map_.find(name);
  if (it != slot_map_.end())
    return it->second;
  MemOper slot = frame_->alloc_local();
  slot_map_.emplace(name, slot);
  return slot;
}

// True if the dst register of `op` is also read before being written.
// Mirrors the RMW table in AsmInstr::use().
static bool is_rmw(OpCode op) {
  switch (op) {
  case OpCode::ADD:
  case OpCode::SUB:
  case OpCode::IMUL:
  case OpCode::AND:
  case OpCode::OR:
  case OpCode::XOR:
  case OpCode::SHL:
  case OpCode::SHR:
  case OpCode::SAR:
  case OpCode::INC:
  case OpCode::DEC:
  case OpCode::NEG:
  case OpCode::NOT:
    return true;
  default:
    return false;
  }
}

// Helper: rewrite abstract registers inside a single operand.
// For each unqiue abstract RegOper or MemOper base/index found, 
// it assigns a scratch register.
// MemOper base/index are always source registers (address calculation = read).
struct ScratchAssign {
  size_t scratch_idx;
  std::string abstract_name;
  bool is_src = false;
  bool is_dst = false;
  MemOper slot;
};

void TrivialRegAlloc::rewrite_instr(AsmInstr &instr,
                                    std::vector<Instruction> &out) {
  // Passthrough: instructions that don't touch abstract registers
  switch (instr.op) {
    case OpCode::RET:
    case OpCode::LEAVE:
    case OpCode::CQO:
    case OpCode::CALL:
      out.push_back(instr);
      return;
    default:
      break;
  }

  // Per-instruction scratch assignment table (max 3 entries)
  std::vector<ScratchAssign> assigns;

  // Find existing assignment or create a new one for an abstract name
  auto get_idx = [&](const std::string &name) -> size_t {
    for (size_t i = 0; i < assigns.size(); ++i) {
      if (assigns[i].abstract_name == name)
        return i;
    }
    assert(assigns.size() < NUM_SCRATCH
           && "trivial reg alloc: > 3 abstract regs in one instruction");
    size_t idx = assigns.size();
    bool is_dst = false; // will be updated later if this is a dst reg
    bool is_src = false; // will be updated later if this is a src reg
    assigns.push_back({idx, name, is_dst, is_src, get_slot(name)});
    return idx;
  };

  bool rmw = is_rmw(instr.op);

  // Rewrite abstract regs in a single operand. Lambdas for the two walks.
  auto rewrite_operand_src = [&](Operand &oper) {
    std::visit(
        [&]<typename T>(T &o) {
          if constexpr (std::is_same_v<T, RegOper>) {
            if (is_abstract(o.name)) {
              size_t i = get_idx(o.name);
              assigns[i].is_src = true;
              o.name = SCRATCH[i];
            }
          } else if constexpr (std::is_same_v<T, MemOper>) {
            if (is_abstract(o.base.name)) {
              size_t i = get_idx(o.base.name);
              assigns[i].is_src = true;
              o.base.name = SCRATCH[i];
            }
            if (o.index.has_value() && is_abstract(o.index->name)) {
              size_t i = get_idx(o.index->name);
              assigns[i].is_src = true;
              o.index->name = SCRATCH[i];
            }
          }
        },
        oper);
  };

  auto rewrite_operand_dst = [&](Operand &oper) {
    std::visit(
        [&]<typename T>(T &o) {
          if constexpr (std::is_same_v<T, RegOper>) {
            if (is_abstract(o.name)) {
              size_t i = get_idx(o.name);
              assigns[i].is_dst = true;
              if (rmw)
                assigns[i].is_src = true;
              o.name = SCRATCH[i];
            }
          } else if constexpr (std::is_same_v<T, MemOper>) {
            // MemOper base/index in dst are still reads (address calc)
            if (is_abstract(o.base.name)) {
              size_t i = get_idx(o.base.name);
              assigns[i].is_src = true;
              o.base.name = SCRATCH[i];
            }
            if (o.index.has_value() && is_abstract(o.index->name)) {
              size_t i = get_idx(o.index->name);
              assigns[i].is_src = true;
              o.index->name = SCRATCH[i];
            }
          }
        },
        oper);
  };

  // Walk src_operands first (all are sources)
  for (auto &oper : instr.src_operands)
    rewrite_operand_src(oper);

  // Walk dst_operands (RegOper = dest, MemOper base/index = source)
  for (auto &oper : instr.dst_operands)
    rewrite_operand_dst(oper);

  // --- Emit the 3-step shuttle ---

  // Pre-load: MOV scratch, [rbp - slot]
  for (auto &a : assigns) {
    if (a.is_src) {
      out.push_back(
          AsmInstr(OpCode::MOV, {reg(SCRATCH[a.scratch_idx])}, {a.slot}));
    }
  }

  // The rewritten instruction (abstract regs replaced with scratches)
  out.push_back(instr);

  // Post-store: MOV [rbp - slot], scratch
  for (auto &a : assigns) {
    if (a.is_dst) {
      out.push_back(
          AsmInstr(OpCode::MOV, {a.slot}, {reg(SCRATCH[a.scratch_idx])}));
    }
  }
}

void TrivialRegAlloc::allocate_func(AsmFunction &func) {
  slot_map_.clear();
  frame_ = &func.frame;

  // r12 is callee-saved. Reserve a stack slot for it. The save/restore
  // instructions live inside the function body (after prologue sets up rbp,
  // before epilogue tears it down via LEAVE).
  MemOper r12_slot = frame_->alloc_local();

  std::vector<Instruction> out;

  // Save r12 as the first body instruction
  out.push_back(AsmInstr(OpCode::MOV, {r12_slot}, {reg("r12")}));

  // Rewrite every instruction
  for (auto &instr : func.instrs) {
    std::visit(
        [&]<typename T>(T &i) {
          if constexpr (std::is_same_v<T, AsmLabel>) {
            out.push_back(i);
          } else if constexpr (std::is_same_v<T, AsmInstr>) {
            rewrite_instr(i, out);
          }
        },
        instr);
  }

  // Restore r12 as the last body instruction
  out.push_back(AsmInstr(OpCode::MOV, {reg("r12")}, {r12_slot}));

  func.instrs = std::move(out);
  func.num_temps = slot_map_.size();
}

void TrivialRegAlloc::allocate(AsmUnit &unit) {
  for (auto &f : unit.functions)
    allocate_func(f);
}

} // namespace eta::codegen
