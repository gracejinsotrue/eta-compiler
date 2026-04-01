#ifndef __CANON_BB_
#define __CANON_BB_

#include <string>
#include <vector>
#include <memory>
#include "ir/ir.hpp"

namespace eta::canon {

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
    
    std::string to_string();
    bool has_terminator() const {
        return !stmts.empty() && ir::is_terminator(*stmts.back());
    }
};


/**
 * Convert a list of statements into a list of basic blocks.
 * Important: the ownership of IR statements are transferred to the blocks.
 */
std::vector<BasicBlock> build_blocks(std::vector<std::unique_ptr<ir::Stmt>> stmts);


/**
 * Convert a list of blocks to statements.
 * Important: the ownership of IR statements are transferred back to the caller.
 */
std::vector<std::unique_ptr<ir::Stmt>> block_to_stmt(std::vector<BasicBlock> blocks);

}

#endif