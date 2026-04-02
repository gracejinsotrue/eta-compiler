#ifndef __CANON_BB_
#define __CANON_BB_

#include <string>
#include <vector>
#include <memory>
#include <variant>
#include "ir/ir.hpp"

namespace eta::canon {

/* Represents phi function inside basic blocks 
 * "dest <- phi(x1, x2, ..., xk)"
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

/** Internal unit for trace scheduling.
 *
 * Invariants after `build_blocks`:
 *  - `label` is always non-empty.
 *  - `stmts` begins with `(LABEL label)`.
 *  - `stmts` ends in a control-transfer statement (CJUMP/JUMP/RETURN),
 *    except after post-canonicalization where redundant JUMPs can be removed.
 */
class BasicBlock {
public:
    std::string label;
    std::vector<std::unique_ptr<ir::Stmt>> stmts;

    std::vector<PhiNode> phi_nodes;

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
};

using BlockList = std::vector<std::unique_ptr<BasicBlock>>;
using StmList = std::vector<std::unique_ptr<ir::Stmt>>;

/**
 * Convert a list of statements into a list of basic blocks.
 * Important: the ownership of IR statements are transferred to the blocks.
 */
BlockList build_blocks(StmList stmts);


/**
 * Convert a list of blocks to statements.
 * Important: the ownership of IR statements are transferred back to the caller.
 */
StmList block_to_stmt(BlockList blocks);

}

#endif