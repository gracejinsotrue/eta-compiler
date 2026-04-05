#include "blockflowgraph.hpp"
#include "backend-utils/def_use_visitor.hpp"

namespace eta::graph {
using eta::graph::Node;
using eta::canon::BasicBlock;
using BlockList = std::list<std::unique_ptr<BasicBlock>>;

Node* BlockFlowGraph::new_node(std::unique_ptr<BasicBlock> block){
    auto node_ptr = newNode();
    node_to_block_[node_ptr] = block.get();
    block_to_node_[block.get()] = node_ptr;
    label_to_node_[block->label()] = node_ptr;
    blocks_.push_back(std::move(block));
    return node_ptr;
}

BlockFlowGraph::BlockFlowGraph(BlockList lst){
    for(auto& block_ptr : lst){ //nodes
        BasicBlock* raw_block_ptr = block_ptr.get();
        auto node_ptr = new_node(std::move(block_ptr));

        std::unordered_set<std::string> block_defs;
        std::unordered_set<std::string> block_uses;

        //USE[block] = set of variables used before defined in this block.
        for (auto& stmt : raw_block_ptr->stmts()) {
            util::DefUseVisitor visitor;
            auto [stmt_defs, stmt_uses] = visitor.get_def_use(*stmt);

            // 1. Add stmt uses to block uses ONLY IF they weren't already defined in this block
            for (const auto& u : stmt_uses) {
                if (block_defs.find(u) == block_defs.end()) {
                    block_uses.insert(u);
                }
            }

            // 2. All stmt defs are block defs
            for (const auto& d : stmt_defs) {
                block_defs.insert(d);
            }
        }

        defs_[node_ptr] = std::move(block_defs);
        uses_[node_ptr] = std::move(block_uses);

    }

    start_ = block_to_node_[blocks_.front().get()];

    for(auto it = blocks_.begin(); it != blocks_.end(); ++it){ //edges
        auto block_ptr = (*it).get();
        if(std::next(it) != blocks_.end()){
            auto next = (*std::next(it)).get();
            if(block_ptr->has_terminator()){
                auto term = block_ptr->get_terminator();
                if(auto jump = term->get_jump()){
                    auto dest_ptr = jump->label_dest_ptr().get();
                    if(auto name_ptr = dynamic_cast<ir::Name *>(dest_ptr)){
                        std::string target = name_ptr->name();
                        add_edge(*block_to_node_[block_ptr], *label_to_node_.at(target));
                    }
                } else if (auto cjump = term->get_cjump()){
                    auto dest1 = cjump->label_t();
                    auto dest2 = cjump->label_f();
                    add_edge(*block_to_node_[block_ptr], *label_to_node_.at(dest1));
                    if(dest2.has_value()){
                        add_edge(*block_to_node_[block_ptr], *label_to_node_.at(dest2.value()));
                    } else { //fall through
                        add_edge(*block_to_node_[block_ptr], *block_to_node_.at(next));
                        //might be problem if last block ends with cjump, which is not possible?
                    }
                } else if (auto _ = term->get_return()){
                    //end
                }
            }
        }
    };
};

using StmList = std::list<ir::Stmt*>;

StmList& BlockFlowGraph::usesite(std::string v){
    return usesite_[v];
}

StmList& BlockFlowGraph::defsite(std::string v){
    return defsite_[v];
}

void BlockFlowGraph::update_def_use(){
    usesite_.clear();
    defsite_.clear();
    defs_.clear();
    uses_.clear();

    for(auto& [node_ptr, block_ptr] : node_to_block_){ //nodes
        std::unordered_set<std::string> block_defs;
        std::unordered_set<std::string> block_uses;

        //USE[block] = set of variables used before defined in this block.
        for (auto& stmt : block_ptr->stmts()) {
            util::DefUseVisitor collector;
            auto [stmt_defs, stmt_uses] = collector.get_def_use(*stmt);

            // 1. Add stmt uses to block uses ONLY IF they weren't already defined in this block
            for (const auto& u : stmt_uses) {
                if (block_defs.find(u) == block_defs.end()) {
                    block_uses.insert(u);
                }
                usesite_[u].push_back(stmt.get());
                auto it = std::prev(usesite_[u].end());
                stmt->use_map_[u] = it;
            }

            // 2. All stmt defs are block defs
            for (const auto& d : stmt_defs) {
                block_defs.insert(d);
                defsite_[d].push_back(stmt.get());
                auto it = std::prev(defsite_[d].end());
                stmt->def_map_[d] = it;
            }
        }

        defs_[node_ptr] = std::move(block_defs);
        uses_[node_ptr] = std::move(block_uses);
    }
}

std::unordered_set<std::string>& BlockFlowGraph::def(Node& n){
    return defs_[&n];
}

std::unordered_set<std::string>& BlockFlowGraph::use(Node& n){
    return uses_[&n];
}

void BlockFlowGraph::print(std::ostream& out) {
    out << "digraph G {\n";
    out << "    node [shape=box, fontname=\"Courier\", fontsize=10];\n\n";

    auto join_set = [](const std::unordered_set<std::string>& s) {
        if (s.empty()) return std::string("{}");
        std::string res = "{ ";
        for (auto it = s.begin(); it != s.end(); ++it) {
            res += *it + (std::next(it) == s.end() ? "" : ", ");
        }
        return res + " }";
    };

    auto escape = [](const std::string& s) {
        std::string res;
        for (char c : s) {
            if (c == '\"') res += "\\\"";
            else if (c == '\\') res += "\\\\";
            else if (c == '\n') res += "\\l"; // Left-align for IR
            else res += c;
        }
        return res;
    };

    // 1. Define Labels
    for (auto const& [node_ptr, block_ptr] : node_to_block_) {
        out << "    node" << node_ptr->key();
        if (block_ptr) { // Check for null pointer!
            out << " [label=\"BLOCK " << node_ptr->key() << "\\l"
                << "USE: " << join_set(use(*node_ptr)) << "\\l"
                << "DEF: " << join_set(def(*node_ptr)) << "\\l"
                << "----------------\\l"
                << escape(block_ptr->to_string()) << "\"]";
        } else {
            out << " [label=\"EMPTY NODE\", color=red]";
        }
        out << ";\n";
    }

    // 2. Define Edges (Separate loop ensures all connections appear)
    for (auto& [node_ptr, _]  : node_to_block_) {
        for (Node* succ : node_ptr->succ()) {
            out << "    node" << node_ptr->key() << " -> node" << succ->key() << ";\n";
        }
    }

    out << "}\n";
    out<<std::endl;
};

}