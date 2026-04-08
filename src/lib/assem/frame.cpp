#include "frame.hpp"
#include "assembly.hpp"

namespace eta::codegen {
MemOper Frame::alloc_local(){
    frame_size += 8;
    return {"rbp", std::nullopt, 0, -frame_size};
};

void Frame::proc_entry_exit(AsmFunction& func, const std::unordered_set<std::string>& used_regs){


};

}