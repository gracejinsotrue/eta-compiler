#include "ssa_cfg.hpp"

namespace eta::ssa {
using eta::graph::Node;
using eta::canon::BasicBlock;
using BlockList = std::vector<std::unique_ptr<BasicBlock>>;

BlockFlowGraph::BlockFlowGraph(BlockList& blocks){
    for(auto& block_ptr : blocks){ //nodes
        auto node_ptr = newNode();
        node_to_block[node_ptr] = block_ptr.get();
        block_to_node[block_ptr.get()] = node_ptr;
        label_to_node[block_ptr->label] = node_ptr;
    }

    start = newNode();
    add_edge(*start, *block_to_node[blocks.front().get()]);

    for(auto it = blocks.begin(); it != blocks.end(); ++it){ //edges
        auto block_ptr = (*it).get();
        if(std::next(it) != blocks.end()){
            auto next = (*std::next(it)).get();
            if(block_ptr->has_terminator()){
                auto term = block_ptr->get_terminator();
                if(auto jump = term->get_jump()){
                    auto dest_ptr = jump->label_dest_ptr().get();
                    if(auto name_ptr = dynamic_cast<ir::Name *>(dest_ptr)){
                        std::string target = name_ptr->name();
                        add_edge(*block_to_node[block_ptr], *label_to_node[target]);
                    }
                } else if (auto cjump = term->get_cjump()){
                    auto dest1 = cjump->label_t();
                    auto dest2 = cjump->label_f();
                    add_edge(*block_to_node[block_ptr], *label_to_node[dest1]);
                    if(dest2.has_value()){
                        add_edge(*block_to_node[block_ptr], *label_to_node[dest2.value()]);
                    } else { //fall through
                        add_edge(*block_to_node[block_ptr], *block_to_node[next]);
                    }
                } else if (auto ret = term->get_return()){
                    //end
                }
            }
        }
    };
}

void BlockFlowGraph::print(std::ostream& out){
    Graph::print(out, node_to_block);
}

}