#include "GPTreeDebloatMutation.hpp"
#include "method/methods/MO/BNTGP/core/BNTGPIndividual.hpp"
#include "method/methods/MO/BNTGP/gp/GPTypes.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeSubtreeOperations.hpp"

#include <cstdlib>
#include <cassert>
#include <vector>
#include <optional>

namespace bntgp::gp
{
    BNTGPDebloatMutationMSP::BNTGPDebloatMutationMSP(std::mt19937 randomEngine, std::size_t maximumTreeSize) : randomEngine_(randomEngine), maximumTreeSize_(maximumTreeSize) { }

    unsigned int BNTGPDebloatMutationMSP::calculateSubtreeSize(NodeIndex index, const NodeContainer& nodes)
    {
        // TODO improve the implementation by cashing the sizes for each subtreeSize
        if (index == InvalidNodeIndex)
        {
            return 0;
        }

        const GPNode& node = nodes.at(index);
        switch(node.kind)
        {
            case NodeKind::FEATURE:
            case NodeKind::CONST:
                return 1;
            case NodeKind::UNARY:
                return 1 + calculateSubtreeSize(node.left, nodes);
            case NodeKind::BINARY:
                return 1 + calculateSubtreeSize(node.left, nodes) +
                           calculateSubtreeSize(node.right, nodes);
        }
    }

    void BNTGPDebloatMutationMSP::collectTerminals(NodeIndex index, const NodeContainer& nodes, 
                                                   std::vector<NodeIndex>& terminals)
    {
        GPNode currentNode = nodes.at(index);
        switch (currentNode.kind)
        {
            case NodeKind::FEATURE:
            case NodeKind::CONST:
                terminals.push_back(index);
                break;
            case NodeKind::UNARY:
                collectTerminals(currentNode.left, nodes, terminals);
                break;
            case NodeKind::BINARY:
                collectTerminals(currentNode.left, nodes, terminals);
                collectTerminals(currentNode.right, nodes, terminals);
                break;
            default:
                throw std::runtime_error("Unknown kind of GPNode in function " + std::string(__FUNCTION__));
        }
    }


    NodeIndex BNTGPDebloatMutationMSP::selectRandomTerminal(NodeIndex index, const NodeContainer& nodes)
    {
        std::vector<NodeIndex> terminals;
        collectTerminals(index, nodes, terminals);
        assert(terminals.size() > 0);
        std::uniform_int_distribution<int> dist(0, terminals.size()-1);
        int chosenTerminalIndex = dist(randomEngine_);
        return chosenTerminalIndex;
    }

    void BNTGPDebloatMutationMSP::apply(BNTGPIndividual& individual)
    {
        const GPTree& tree = individual.tree();
        const NodeContainer& nodes = tree.nodes();
        const int treeSize = nodes.size();
        std::vector<NodeIndex> preOrderNodesIndices;
        GPTreeSubtreeOperations subtreeOperatons;
        subtreeOperatons.collectNodeIndices(tree, tree.rootIndex(), preOrderNodesIndices);

        const int nodesToRemove = treeSize - maximumTreeSize_ + 1; //Extra node for the replacement terminal node

        if (nodesToRemove <= 0)
        {
            return;
        }

        std::optional<NodeIndex> bestCandidateIndex = std::nullopt;
        int bestCandidateDistance = std::numeric_limits<int>::max();

        for (NodeIndex currentIndex : preOrderNodesIndices)
        {
            const unsigned int subtreeSize = calculateSubtreeSize(currentIndex, nodes);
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

        assert(bestCandidateIndex);
        assert(bestCandidateDistance < treeSize);

        NodeIndex replacementNode = selectRandomTerminal(bestCandidateIndex.value(), nodes);
        GPNode replacement(nodes.at(replacementNode));
        GPTree prunedTree = subtreeOperatons.pruneSubtree(tree, { bestCandidateIndex.value() }, { replacement } );
        GPTree& treeToModify = individual.treeForModification();
        treeToModify.replaceStorage(prunedTree.nodes(), prunedTree.rootIndex());
    };
}
