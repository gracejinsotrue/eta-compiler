/**
 * Frame class represents the activation record of a single function invocation.
 * It accumulates stack-related informations *specific to the target machine and ABI rules*.
 * 
 * FYI: The reason static const vectors are inside functions is to avoide undefined behavior
 * when the static members are accessed before initialization (C++ niche thing).
 * Probably doesn't matter.
 */

#pragma once

#include <vector>
#include <string>
#include <unordered_set>
#include <algorithm>
#include "temp_map.hpp"

//forward declaration
namespace eta::codegen{
    class MemOper;
    class AsmFunction;
}


namespace eta::codegen {
struct Frame : public TempMap {
    
    std::string name;          // function name
    int frame_size = 0;        // total bytes allocated, finalized after coloring

    // ── Register classes ─────────────────────────────────────────────────────
    static const std::vector<std::string>& callee_saved(){
        static const std::vector<std::string> callee_saved_regs = {
            "rbx", "r12", "r13", "r14", "r15", "rbp"};
        return callee_saved_regs;
    }

    static const std::vector<std::string>& caller_saved(){
        static const std::vector<std::string> caller_saved_regs = {
            "rax", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11"};
        return caller_saved_regs;
    }

    // All registers available for coloring (caller + callee saved, minus rsp)
    static const std::vector<std::string>& allocatable() {
        static const std::vector<std::string> regs = {
            "rax", "rbx", "rcx", "rdx", "rsi", "rdi",
            "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15"
        };
        return regs;
    }

    static const TempList get_implicit_defs(OpCode op) {
        switch (op) {
            case OpCode::IDIV: 
                return {"rax", "rdx"};
            case OpCode::CQO:  
                return {"rdx"};
            case OpCode::CALL: 
                return {"rax", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11"};
            default: 
                return {};
        }
    }

    static const TempList get_implicit_uses(OpCode op) {
        switch (op) {
            case OpCode::IDIV: 
                return {"rax", "rdx"};
            default: 
                return {}; 
        }
    }


    // ── Calling convention ────────────────────────────────────────────────────

    /* Called by instruction selector. */
    static const std::vector<std::string>& arg_regs() {
        static const std::vector<std::string> regs = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
        return regs;
    }

    static const std::string& arg_reg(size_t i) {
        return arg_regs()[i];
    }

    static size_t max_reg_args() {
        return arg_regs().size();
    }

    // ── Spill slot allocation ─────────────────────────────────────────────────

    // Called by register allocator when a temp must be spilled.
    // Grows frame_size by 8, returns a MemOper of [rbp - frame_size]
    MemOper alloc_local();


    // ── Prologue / epilogue (procEntryExit) ───────────────────────────────────

    // Called once after codegen.
    // Prepend/append instructions to instrs to:
    //   - emit label, push rbp, mov rbp rsp, sub rsp frame_size
    //   - save/restore callee-saved registers that appear in `used`
    //   - emit leave + ret
    // `used` is the set of physical registers the allocator actually colored into.
    void proc_entry_exit(AsmFunction& func, const std::unordered_set<std::string>& used_regs);


    //inherited from TempMap
    std::optional<std::string> to_string(const std::string& temp) override {
        if (is_real_register(temp)) return temp;
        return std::nullopt;
    }

    const bool is_real_register(const std::string& temp){
        static const std::unordered_set<std::string> regs = {
            "rax", "rbx", "rcx", "rdx", "rsi", "rdi",
            "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15"
            };
        return regs.count(temp);
    }
};
}