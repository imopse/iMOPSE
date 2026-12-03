#include "GPTreeDebloatMutation.hpp"
#include "method/methods/MO/BNTGP/core/BNTGPIndividual.hpp"
#include "method/methods/MO/BNTGP/gp/FeatureValues.hpp"
#include "method/methods/MO/BNTGP/gp/GPTree.hpp"
#include "method/methods/MO/BNTGP/gp/GPTypes.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeSubtreeOperations.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeEvaluator.hpp"

#include <algorithm>

namespace bntgp::gp
{

    BNTGPDebloatMutationPBP::BNTGPDebloatMutationPBP(std::vector<FeatureValuesView> features,
                                                     const double acceptablePValue, 
                                                     const int numberOfPermutations,
                                                     std::mt19937 rng) :
        featuresForTests_(features), rng_(rng), acceptablePValue_(acceptablePValue), numberOfPermutations_(numberOfPermutations), shuffledCashe_(rng)
    { 
        assert(features.size() > 0);
    }
    bool BNTGPDebloatMutationPBP::findNodeAndSetStateTo(NodeState stateToFind,
                                                        NodeState stateToSet,
                                                        NodeIndex index, 
                                                        const GPTree::NodeContainer& nodes, 
                                                        std::vector<NodeState>& nodeStates)
    {
        if (index == InvalidNodeIndex || nodeStates[index] == NodeState::PRUNED)
        {
            return false;
        }
        if (nodeStates[index] == stateToFind)
        {
            nodeStates[index] = stateToSet;
            return true;
        }
        const GPNode& node = nodes.at(index);
        if(findNodeAndSetStateTo(stateToFind, stateToSet, node.left, nodes, nodeStates) ||
           findNodeAndSetStateTo(stateToFind, stateToSet, node.right, nodes, nodeStates))
        {
            return true;
        }
        return false;
    }

    template <typename Recurse>
    double BNTGPDebloatMutationPBP::evaluateNode(NodeIndex index, 
                                                 FeatureValuesView individual,
                                                 const GPTree::NodeContainer& nodes,
                                                 Recurse && recurse)
    {
        const GPNode& node = nodes.at(index);
        double nodeValue;
        switch (node.kind)
        {
            case NodeKind::CONST:
                nodeValue = node.constant;
            case NodeKind::FEATURE:
                nodeValue = individual[node.feature];
        case NodeKind::BINARY:
            {
                double leftValue = recurse(node.left);
                double rightValue = recurse(node.right);
                switch(node.binaryOperation)
                {
                    case BinaryOp::ADD:
                        nodeValue = leftValue + rightValue;
                        break;
                    case BinaryOp::SUB:
                        nodeValue = leftValue - rightValue;
                        break;
                    case BinaryOp::MUL:
                        nodeValue = leftValue * rightValue;
                        break;
                    case BinaryOp::DIV:
                        nodeValue = leftValue / rightValue;
                        break;
                    case BinaryOp::MIN:
                        nodeValue = std::min(leftValue, rightValue); 
                        break;
                    case BinaryOp::MAX:
                        nodeValue = std::max(leftValue, rightValue); 
                        break;
                }
            }
            case NodeKind::UNARY:
            {
                double childValue = recurse(node.left);
                switch(node.unaryOperation)
                {
                    case UnaryOp::NEG:
                        nodeValue = -1.0 * childValue;
                        break;
                    case UnaryOp::ABS:
                        nodeValue = std::abs(childValue);
                        break;
                }
            }
        }
        return nodeValue;
    }

    double BNTGPDebloatMutationPBP::treeEvaluatePrune(NodeIndex index, 
                                                      FeatureValuesView individual,
                                                      const GPTree::NodeContainer& nodes, 
                                                      std::vector<NodeState>& nodeStates,
                                                      const TreeValues& expectedValues)
    {
        if (nodeStates[index] == NodeState::PRUNED || nodeStates[index] == NodeState::TESTING)
        {
            return expectedValues[index];
        }
        auto recurse = [&](NodeIndex index)
        {
            return treeEvaluatePrune(index, individual, nodes, nodeStates, expectedValues);
        };
        return evaluateNode(index, individual, nodes, recurse);
    }

    double BNTGPDebloatMutationPBP::treeEvaluateAccumulate(NodeIndex index, 
                                                          FeatureValuesView individual,
                                                          const GPTree::NodeContainer& nodes, 
                                                          TreeValues& accumulator)
    {
    auto recurse = [&](NodeIndex index)
    {
        return treeEvaluateAccumulate(index, individual, nodes, accumulator);
    };

    double nodeValue = evaluateNode(index, individual, nodes, recurse);
        accumulator[index] += nodeValue;
        return nodeValue;
    }
    double BNTGPDebloatMutationPBP::runPermutationTest(TreeValues A,
                                                       TreeValues B)
    {
        assert(A.size() == B.size());
        std::for_each(A.begin(), A.end(), [](double& value) { value = std::sqrt(std::abs(value)); });
        std::for_each(B.begin(), B.end(), [](double& value) { value = std::sqrt(std::abs(value)); });

        TreeValues combined = A;
        combined.insert(combined.end(), B.cbegin(), B.cend());
        TreeValues originalCombined = combined;

        const int sizeA = A.size();
        const int sizeB = B.size();

        auto mean = [](const TreeValues& vector) 
        {
            return std::accumulate(vector.cbegin(), vector.cend(), 0.0) / vector.size();
        };
        double permutationNumber = numberOfPermutations_;
        if (std::pow(2, combined.size()) < numberOfPermutations_)
        {
            permutationNumber = std::pow(2, combined.size());
        }

        double observedDifference = mean(A) - mean(B);
        int count = 0;

        if (!shuffledCashe_.valid(combined.size(), permutationNumber))
        {
            shuffledCashe_.generate(combined.size(), permutationNumber);
        }

        for (int i = 0; i < permutationNumber; i++)
        {
            auto& shuffled = shuffledCashe_.get(i);
            for (int j = 0; j < combined.size(); j++)
            {
                combined[j] = originalCombined[shuffled[j]];
            }
            double meanA = std::accumulate(combined.cbegin(), combined.cbegin() + sizeA, 0.0) / sizeA;
            double meanB = std::accumulate(combined.cbegin() + sizeB, combined.cend(), 0.0) / sizeB;
            double permutedDifference = meanA - meanB;
            if (std::abs(permutedDifference) >= std::abs(observedDifference))
            {
                count++;
            }
        }
        return static_cast<double>((count + 1)) / (permutationNumber + 1);
    }

    void BNTGPDebloatMutationPBP::initalizePruning(NodeIndex rootIndex, 
                                                   const GPTree::NodeContainer& nodes,
                                                   std::vector<NodeState>& nodesState,
                                                   TreeValues& nodesExpectedValues,
                                                   TreeValues& unprunedTreeValues)
    {
        for (const FeatureValuesView& feature : featuresForTests_)
        {
            double value = treeEvaluateAccumulate(rootIndex, feature, nodes, nodesExpectedValues);
            unprunedTreeValues.push_back(value);
        }

        const int featuresValuesAmount = featuresForTests_.size();
        std::for_each(nodesExpectedValues.begin(), nodesExpectedValues.end(), 
                [featuresValuesAmount](double& value) { 
                value = value / featuresValuesAmount;
                });
        

        // Set all nodes except CONST to UNTESTED
        for (NodeIndex index = 0; index < nodes.size(); index++)
        {
            const GPNode& node = nodes.at(index);
            nodesState[index] = node.kind == NodeKind::CONST ? 
                                                         NodeState::FAILED :
                                                         NodeState::UNTESTED;
        }
    }

    void BNTGPDebloatMutationPBP::findSubtreesToPrune(NodeIndex rootIndex,
                                                      const GPTree::NodeContainer& nodes,
                                                      TreeValues& unprunedTreeValues, 
                                                      const TreeValues& nodesExpectedValues, 
                                                      std::vector<NodeState>& nodesState)
    {
        while(findNodeAndSetStateTo(NodeState::UNTESTED, NodeState::TESTING, 
                                    rootIndex, nodes, nodesState))
        {
            TreeValues prunedTreeValues;
            prunedTreeValues.reserve(featuresForTests_.size());
            for (const FeatureValuesView& feature : featuresForTests_)
            {
                double value = treeEvaluatePrune(rootIndex, feature, nodes, 
                                                 nodesState, nodesExpectedValues);
                prunedTreeValues.push_back(value);
            }
            double pValue = runPermutationTest(prunedTreeValues, unprunedTreeValues);
            bool testPassed = pValue >= acceptablePValue_;
            if (!testPassed)
            {
                assert(findNodeAndSetStateTo(NodeState::TESTING, NodeState::FAILED,
                                          rootIndex, nodes, nodesState));
                continue;
            }
            assert(findNodeAndSetStateTo(NodeState::TESTING, NodeState::PRUNED,
                                  rootIndex, nodes, nodesState));
        }
    }

    void BNTGPDebloatMutationPBP::apply(BNTGPIndividual& individual)
    {
        const GPTree& tree = individual.tree();
        const GPTree::NodeContainer& nodes = tree.nodes();
        const int treeSize = nodes.size();


        TreeValues     nodesExpectedValues(treeSize, 0.0);
        TreeValues     unprunedTreeValues;
        unprunedTreeValues.reserve(featuresForTests_.size());
        std::vector<NodeState> nodesState(treeSize, NodeState::UNTESTED);

        initalizePruning(tree.rootIndex(),
                         nodes,
                         nodesState,
                         nodesExpectedValues,
                         unprunedTreeValues);

        findSubtreesToPrune(tree.rootIndex(), 
                            nodes, 
                            unprunedTreeValues, 
                            nodesExpectedValues, 
                            nodesState);

        std::vector<NodeIndex> nodesToPrune;
        GPTree::NodeContainer replacingNodes;
        for (NodeIndex i = 0; i < nodesState.size(); i++)
        {
            if (nodesState[i] == NodeState::PRUNED)
            {
                nodesToPrune.push_back(i);
                GPNode replacementNode;
                replacementNode.kind = NodeKind::CONST;
                replacementNode.constant = nodesExpectedValues[i];
                replacingNodes.push_back(std::move(replacementNode));
            }
        }

        GPTreeSubtreeOperations subtreeOperatons;
        GPTree prunedTree = subtreeOperatons.pruneSubtree(tree, nodesToPrune, replacingNodes);

        GPTree& modifyTree = individual.treeForModification();
        modifyTree.replaceStorage(prunedTree.nodes(), prunedTree.rootIndex());
    };

    BNTGPDebloatMutationPBP::ShuffledCashe::ShuffledCashe(std::mt19937 rng) : rng_(rng)
    {
    }
    
    bool BNTGPDebloatMutationPBP::ShuffledCashe::valid(std::size_t size, std::size_t permutations) const
    {
        return cashe_.size() == permutations && 
               std::all_of(cashe_.cbegin(), cashe_.cend(), 
                       [size](const std::vector<size_t>& vec) { return vec.size() == size; });
    }

    void BNTGPDebloatMutationPBP::ShuffledCashe::generate(std::size_t size, std::size_t permutations)
    {
        cashe_.clear();
        cashe_.reserve(permutations);
        for (std::size_t i = 0; i < permutations; ++i)
        {
            std::vector<size_t> indices(size);
            std::iota(indices.begin(), indices.end(), 0);
            std::shuffle(indices.begin(), indices.end(), rng_);
            cashe_.push_back(std::move(indices));
        }
    }

    const std::vector<size_t>& BNTGPDebloatMutationPBP::ShuffledCashe::get(size_t index) const
    {
        assert(index < cashe_.size());
        return cashe_[index];
    }
}

