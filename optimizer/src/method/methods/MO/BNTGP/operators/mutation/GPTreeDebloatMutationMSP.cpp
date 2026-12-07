#include "GPTreeDebloatMutation.hpp"
#include "method/methods/MO/BNTGP/core/BNTGPIndividual.hpp"
#include "method/methods/MO/BNTGP/gp/GPTypes.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeSubtreeOperations.hpp"

#include <cstdlib>
#include <cassert>
#include <vector>

namespace bntgp::gp
{
    BNTGPDebloatMutationMSP::BNTGPDebloatMutationMSP(std::mt19937 randomEngine, std::size_t maximumTreeSize) : randomEngine_(randomEngine), maximumTreeSize_(maximumTreeSize) { }

    unsigned int BNTGPDebloatMutationMSP::calculateSubtreeSize(NodeIndex index, const NodeContainer& nodes, std::vector<double>& valuesCache)
    {
        if (index == InvalidNodeIndex)
        {
            return 0;
        }

        const GPNode& node = nodes.at(index);
        switch(node.kind)
        {
            case NodeKind::FEATURE:
            case NodeKind::CONST:
                valuesCache[index] = 1;
                return 1;
            case NodeKind::UNARY:
                valuesCache[index] = 1 + calculateSubtreeSize(node.left, nodes, valuesCache);
                return valuesCache[index];
            case NodeKind::BINARY:
                valuesCache[index] = 1 + calculateSubtreeSize(node.left, nodes, valuesCache) +
                                      calculateSubtreeSize(node.right, nodes, valuesCache);
                return valuesCache[index];
        }
    }


    void BNTGPDebloatMutationMSP::apply(BNTGPIndividual& individual)
    {
        const GPTree& tree = individual.tree();
        const NodeContainer& nodes = tree.nodes();
        const int treeSize = nodes.size();
        std::vector<NodeIndex> preOrderNodesIndices;
        GPTreeSubtreeOperations subtreeOperations;
        subtreeOperations.collectNodeIndices(tree, tree.rootIndex(), preOrderNodesIndices);
        std::vector<double> valuesCache(treeSize, 0.0);
        calculateSubtreeSize(preOrderNodesIndices[0], nodes, valuesCache);

        const int nodesToRemove = treeSize - maximumTreeSize_ + 1; //Extra node for the replacement terminal node

        if (nodesToRemove <= 1)
        {
            return;
        }

        NodeIndex bestCandidateIndex = tree.rootIndex();
        int bestCandidateDistance = tree.nodeCount() - nodesToRemove;
        for (NodeIndex currentIndex : preOrderNodesIndices)
        {
            const unsigned int subtreeSize = valuesCache[currentIndex];
            const int subtreeDistance =  subtreeSize - nodesToRemove; 
            if (subtreeDistance < 0)
            {
                continue;
            }
            if (!bestCandidateIndex)
            {
                bestCandidateIndex = currentIndex;
                bestCandidateDistance = subtreeDistance;
                continue;
            }
            if (subtreeDistance < bestCandidateDistance)
            {
                bestCandidateIndex = currentIndex;
                bestCandidateDistance = subtreeDistance;
            }
            if (subtreeDistance == 0)
            {
                break;
            }
        }

        assert(bestCandidateDistance < treeSize);

        NodeIndex replacementNode = subtreeOperations.selectRandomTerminal(bestCandidateIndex, nodes, randomEngine_);
        GPNode replacement(nodes.at(replacementNode));
        GPTree prunedTree = subtreeOperations.pruneSubtree(tree, { bestCandidateIndex }, { replacement } );
        GPTree& treeToModify = individual.treeForModification();
        treeToModify.replaceStorage(prunedTree.nodes(), prunedTree.rootIndex());
    };
}
