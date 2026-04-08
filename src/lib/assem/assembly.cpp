#include "assembly.hpp"

namespace eta::codegen{

TempList AsmInstr::def() {
    TempList result = Frame::get_implicit_defs(op);

    for (const auto& oper : dst_operands) {
      std::visit([&](const auto& o) {
        using T = std::decay_t<decltype(o)>; //boilerplate
        if constexpr (std::is_same_v<T, RegOper>) {
          result.push_back(o.name);
        }
      }, oper);
    }

    return result;
}




TempList AsmInstr::use() {
    TempList result = Frame::get_implicit_uses(op);
    //sources
    for (const auto& oper : src_operands) {
        std::visit([&](const auto& o) {
            using T = std::decay_t<decltype(o)>;
            if constexpr (std::is_same_v<T, RegOper>) {
                result.push_back(o.name);
            } else if constexpr (std::is_same_v<T, MemOper>) {
                if (!o.base.name.empty())  result.push_back(o.base.name);
                if (o.index.has_value()) result.push_back(o.index.value().name);
            }
        }, oper);
    }
    //mem dest uses
    for (const auto& oper : dst_operands) {
        std::visit([&](const auto& o) {
            using T = std::decay_t<decltype(o)>;
            if constexpr (std::is_same_v<T, MemOper>) {
                if (!o.base.name.empty())  result.push_back(o.base.name);
                if (o.index.has_value()) result.push_back(o.index.value().name);
            }
        }, oper);
    }

    return result;
}
}