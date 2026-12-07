#pragma once

#include "GPTree.hpp"
#include "method/methods/MO/BNTGP/gp/GPTypes.hpp"

#include <random>
#include <vector>

namespace bntgp::gp
{
    class GPTreeSubtreeOperations final
    {
    public:
        void collectNodeIndices(
            const GPTree& tree,
            NodeIndex subtreeRoot,
            std::vector<NodeIndex>& output
        ) const;

        [[nodiscard]]
        GPTree extractSubtree(
            const GPTree& source,
            NodeIndex subtreeRoot
        );

        [[nodiscard]]
        GPTree graftSubtree(
            const GPTree& host,
            NodeIndex replacedNode,
            const GPTree& donor
        );

        [[nodiscard]]
        GPTree pruneSubtree(
                const GPTree& tree,
                std::vector<NodeIndex> indicesToPrune,
                std::vector<GPNode> replacementNodes
        );

        [[nodiscard]]
        NodeIndex selectRandomTerminal(
                NodeIndex index,
                const GPTree::NodeContainer& nodes,
                std::mt19937& randomEngine);


    private:
        std::vector<NodeIndex> traversalOrder_{};

        std::vector<NodeIndex> hostRemap_{};

        std::vector<NodeIndex> donorRemap_{};
    };
}
