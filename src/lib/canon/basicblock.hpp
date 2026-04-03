#ifndef __CANON_BB_
#define __CANON_BB_

#include <string>
#include <vector>
#include <memory>
#include <variant>
#include <list>
#include "ir/ir.hpp"

namespace eta::canon {

/* Represents phi function inside basic blocks 
 * "dest <- phi(x1, x2, ..., xk)"
 * Used for re-naming variables during SSA conversion.
*/
struct PhiNode {
    std::string dest;
    std::vector<std::string> variables;
    
    PhiNode(std::string d, std::vector<std::string> v) 
        : dest(std::move(d)), variables(std::move(v)) {}

    std::string to_string(){
        std::ostringstream oss;
        oss << dest << " <- " << "𝛟(";
        for(std::string var : variables){
            oss << " " << var;
        }
        oss << ")";
        return oss.str();
    }
};

/** 
 * Invariants after `build_blocks`:
 *  - `label` is always non-empty.
 *  - `stmts` begins with `(LABEL label)`.
 *  - `stmts` ends in a control-transfer statement (CJUMP/JUMP/RETURN),
 *    except after post-canonicalization where redundant JUMPs can be removed.
 *  - Any phi statements come between label and other statements:
 *    [Label, Phi, Others, Terminator]
 */
class BasicBlock {
public:
    std::string label;
    std::list<std::unique_ptr<ir::Stmt>> stmts;
    std::list<PhiNode> phi_nodes;

    std::string to_string();
    bool has_terminator() const {
        return !stmts.empty() && stmts.back()->is_terminator();
    }

    ir::Stmt* get_terminator() const {
        if(has_terminator()){
            return stmts.back().get();
        }
        return nullptr;
    }

    /* Check basic block invariant */
    void check();
};


using BlockList = std::list<std::unique_ptr<BasicBlock>>;
using StmList = std::list<std::unique_ptr<ir::Stmt>>;

/**
 * Convert a list of statements into a list of basic blocks.
 * Important: the ownership of IR statements are transferred to the blocks.
 */
BlockList build_blocks(StmList stmts);


/**
 * Convert a list of blocks to statements.
 * Important: the ownership of IR statements are transferred back to the caller.
 * Important2: this transforms blocks into statements assuming all blocks are
 * placed in the correct order. In otherwords, it interprets next-index block
 * as the fall through in absence of explicit control transfer.
 * Therefore, either ensure that every block has explicit control transfer, or
 * do not use this.
 * 
 * TODO: find ways to translate blocks to statement using the control flow graph instead.
 */
StmList block_to_stmt(BlockList blocks);

}

#endif