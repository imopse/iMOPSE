#include "GPTreeDebloatMutation.hpp"
#include "method/methods/MO/BNTGP/core/BNTGPIndividual.hpp"
#include "method/methods/MO/BNTGP/gp/FeatureValues.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeEvaluator.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeSubtreeOperations.hpp"

#include <eigen3/Eigen/Dense>
#include <optional>
#include <unordered_set>

namespace bntgp::gp
{
    BNTGPDebloatMutationIBP::BNTGPDebloatMutationIBP(std::vector<FeatureValuesView> featureValues, std::mt19937 rng) : featureValues_(featureValues), rng_(rng) {};

    double BNTGPDebloatMutationIBP::evaluateAllNodes(NodeIndex index, FeatureValuesView& individual, const GPTree::NodeContainer& nodes, std::vector<std::optional<double>>& nodeValues)
    {
        auto recurse = [&](NodeIndex childIndex) {
            return this->evaluateAllNodes(childIndex, individual, nodes, nodeValues);
        };
        if (index == InvalidNodeIndex)
        {
            return 0.0;
        }
        double value = evaluateNode(index, individual, nodes, recurse);
        nodeValues[index] = value;
        return value;
    }

    void BNTGPDebloatMutationIBP::traverseTree(NodeIndex index, 
                                              const GPTree::NodeContainer& nodes, 
                                              const std::unordered_set<NodeIndex>& subtreesToPrune, 
                                              std::unordered_set<NodeIndex>& isReachable) 
    {
        if (subtreesToPrune.count(index) > 0) 
        {
            isReachable.insert(index);
            return;
        }
        const GPNode& node = nodes.at(index);
        switch(node.kind) 
        {
            case NodeKind::UNARY:
                traverseTree(node.left, nodes, subtreesToPrune, isReachable);
                break;
            case NodeKind::BINARY:
                traverseTree(node.left, nodes, subtreesToPrune, isReachable);
                traverseTree(node.right, nodes, subtreesToPrune, isReachable);
                break;
            default:
                break;
        }

    }
    
    void BNTGPDebloatMutationIBP::apply(BNTGPIndividual& individual)
    {
        std::size_t numOfNodes = individual.tree().nodes().size();
        std::size_t numOfFeatures = featureValues_.size();

        NodeIndex rootIndex = individual.tree().rootIndex();

        std::vector<std::vector<double>> matrixOfNodeValues;

        for (std::size_t i = 0; i < numOfFeatures; ++i)
        {
            matrixOfNodeValues.reserve(numOfFeatures);
            std::vector<std::optional<double>> nodeValues(numOfNodes, std::nullopt);
            evaluateAllNodes(rootIndex, 
                             featureValues_[i], 
                             individual.tree().nodes(), 
                             nodeValues);
            
            std::vector<double> nodeValuesDouble;
            for (std::size_t j = 0; j < numOfNodes; ++j)
            {
                if (!nodeValues[j].has_value())
                {
                    throw std::runtime_error("Node value not computed for node index: " + std::to_string(j));
                }
                nodeValuesDouble.push_back(nodeValues[j].value());
            }
            matrixOfNodeValues.push_back(std::move(nodeValuesDouble));
        }

        Eigen::MatrixXd nodeValuesMatrix(numOfFeatures, numOfNodes);

        for (std::size_t i = 0; i < numOfFeatures; ++i)
        {
            for (std::size_t j = 0; j < numOfNodes; ++j)
            {
                nodeValuesMatrix(i, j) = matrixOfNodeValues[i][j];
            }
        }

        Eigen::VectorXd expectedValues(numOfFeatures);

        for (std::size_t i = 0; i < numOfFeatures; ++i)
        {
            expectedValues(i) = nodeValuesMatrix(i, rootIndex);
        }
        
        Eigen::VectorXd beta = nodeValuesMatrix.completeOrthogonalDecomposition().solve(expectedValues);

        double maxBeta = beta.maxCoeff();
        std::vector<NodeImportance> reversedValues; 
        reversedValues.reserve(numOfNodes);
        for (std::size_t i = 0; i < numOfNodes; ++i)
        {
            reversedValues.push_back({ i, maxBeta - beta(i)});
        }
        std::sort(reversedValues.begin(), reversedValues.end());

        double firstQuartile =  reversedValues[reversedValues.size() / 4].importance;
        double thirdQuartile = reversedValues[3 * reversedValues.size() / 4].importance;
        double outlierTreshold = thirdQuartile + 1.5 * (thirdQuartile - firstQuartile);


        std::vector<NodeIndex> subtreesToPrune;
        for (std::size_t i = 0; i < numOfNodes; ++i)
        {
            if (reversedValues[i].importance > outlierTreshold)
            {
                subtreesToPrune.push_back(reversedValues[i].index);
            }
        }

        // Remove all nodes that are part of pruned subtrees
        std::unordered_set<NodeIndex> reachableNodes;
        std::unordered_set<NodeIndex> subtreesToPruneSet(subtreesToPrune.cbegin(), subtreesToPrune.cend());
        traverseTree(individual.tree().rootIndex(), individual.tree().nodes(), subtreesToPruneSet, reachableNodes);
        std::vector<NodeIndex> nodesToPrune;
        for (NodeIndex index : subtreesToPrune)
        {
            if (reachableNodes.count(index) > 0)
            {
                nodesToPrune.push_back(index);
            }
        }

        GPTreeSubtreeOperations subtreeOperations;
        std::vector<GPNode> randomTerminals;
        for (NodeIndex index : nodesToPrune)
        {
            NodeIndex randomTerminal = subtreeOperations.selectRandomTerminal(index, individual.tree().nodes(), rng_);
            randomTerminals.push_back(individual.tree().node(randomTerminal));
        }

        GPTree prunedTree = subtreeOperations.pruneSubtree(individual.tree(), nodesToPrune, randomTerminals);
        GPTree& treeToModify = individual.treeForModification();
        treeToModify.replaceStorage(prunedTree.nodes(), prunedTree.rootIndex());
    };
}
