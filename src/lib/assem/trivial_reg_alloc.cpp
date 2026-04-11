#include "reg_alloc.hpp"
#include <cassert>
#include <variant>
#include <type_traits>

namespace eta::codegen {

bool TrivialRegAlloc::is_abstract(const RegType &r) const {
    return std::holds_alternative<temp::Temp>(r);
}

MemOper TrivialRegAlloc::get_slot(const temp::Temp &name) {
    auto it = slot_map_.find(name);
    if (it != slot_map_.end())
        return it->second;
    MemOper slot = frame_->alloc_spill_slot(); 
    slot_map_.emplace(name, slot);
    return slot;
}

static bool is_rmw(OpCode op) {
    switch (op) {
        case OpCode::ADD: case OpCode::SUB: case OpCode::IMUL:
        case OpCode::AND: case OpCode::OR:  case OpCode::XOR:
        case OpCode::SHL: case OpCode::SHR: case OpCode::SAR:
        case OpCode::INC: case OpCode::DEC: case OpCode::NEG:
        case OpCode::NOT:
            return true;
        default:
            return false;
    }
}

struct ScratchAssign {
    size_t scratch_idx;
    temp::Temp abstract_name;
    bool is_src = false;
    bool is_dst = false;
    MemOper slot;
};

void TrivialRegAlloc::rewrite_instr(AsmInstr &instr,
                                    std::vector<Instruction> &out) {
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

    std::vector<ScratchAssign> assigns;

    auto get_idx = [&](const temp::Temp &r) -> size_t {
        for (size_t i = 0; i < assigns.size(); ++i) {
            if (assigns[i].abstract_name == r)
                return i;
        }

        assert(assigns.size() < NUM_SCRATCH && "trivial reg alloc: > 3 abstract regs");
        
        size_t idx = assigns.size();
        assigns.push_back({idx, r, false, false, get_slot(r)});
        return idx;
    };

    bool rmw = is_rmw(instr.op);

    auto rewrite_operand_src = [&](Operand &oper) {
        std::visit([&](auto &o) {
            using T = std::decay_t<decltype(o)>;
            if constexpr (std::is_same_v<T, RegOper>) {
                if (is_abstract(o.reg)) {
                    size_t i = get_idx(std::get<temp::Temp>(o.reg));
                    assigns[i].is_src = true;
                    o.reg = SCRATCH[i]; // Replace variant with physical Reg
                }
            } else if constexpr (std::is_same_v<T, MemOper>) {
                if (o.base && is_abstract(o.base->reg)) {
                    size_t i = get_idx(std::get<temp::Temp>(o.base->reg));
                    assigns[i].is_src = true;
                    o.base->reg = SCRATCH[i];
                }
                if (o.index && is_abstract(o.index->reg)) {
                    size_t i = get_idx(std::get<temp::Temp>(o.index->reg));
                    assigns[i].is_src = true;
                    o.index->reg = SCRATCH[i];
                }
            }
        }, oper);
    };

    auto rewrite_operand_dst = [&](Operand &oper) {
        std::visit([&](auto &o) {
            using T = std::decay_t<decltype(o)>;
            if constexpr (std::is_same_v<T, RegOper>) {
                if (is_abstract(o.reg)) {
                    size_t i = get_idx(std::get<temp::Temp>(o.reg));
                    assigns[i].is_dst = true;
                    if (rmw) assigns[i].is_src = true;
                    o.reg = SCRATCH[i];
                }
            } else if constexpr (std::is_same_v<T, MemOper>) {
                if (o.base && is_abstract(o.base->reg)) {
                    size_t i = get_idx(std::get<temp::Temp>(o.base->reg));
                    assigns[i].is_src = true;
                    o.base->reg = SCRATCH[i];
                }
                if (o.index && is_abstract(o.index->reg)) {
                    size_t i = get_idx(std::get<temp::Temp>(o.index->reg));
                    assigns[i].is_src = true;
                    o.index->reg = SCRATCH[i];
                }
            }
        }, oper);
    };

    for (auto &oper : instr.src_operands) rewrite_operand_src(oper);
    for (auto &oper : instr.dst_operands) rewrite_operand_dst(oper);

    // Shuttle Pre-load
    for (const auto &a : assigns) {
        if (a.is_src) {
            out.push_back(AsmInstr(OpCode::MOV, {reg(SCRATCH[a.scratch_idx])}, {a.slot}));
        }
    }

    out.push_back(instr);

    // Shuttle Post-store
    for (const auto &a : assigns) {
        if (a.is_dst) {
            out.push_back(AsmInstr(OpCode::MOV, {a.slot}, {reg(SCRATCH[a.scratch_idx])}));
        }
    }
}
}