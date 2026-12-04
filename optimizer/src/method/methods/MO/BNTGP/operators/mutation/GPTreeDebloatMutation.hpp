#pragma once
#include "../../core/BNTGPIndividual.hpp"
#include "method/methods/MO/BNTGP/gp/FeatureValues.hpp"
#include <optional>
#include <random>
#include <unordered_set>

namespace bntgp::gp
{

    class ABNTGPDebloatMutation
    {
    public:
    virtual void apply( BNTGPIndividual& individual) = 0;
    };

    class BNTGPDebloatMutationMSP : public ABNTGPDebloatMutation
    {
    using NodeContainer = std::vector<GPNode>;
    public:
        BNTGPDebloatMutationMSP(std::mt19937 randomEngine, std::size_t maximumTreeSize);
        virtual void apply(BNTGPIndividual& individual) override;
    private:
        unsigned int calculateSubtreeSize(NodeIndex index, const NodeContainer& nodes, std::vector<double>& valuesCache);
        NodeIndex selectRandomTerminal(NodeIndex index, const NodeContainer& nodes);
        void collectTerminals(NodeIndex index, const NodeContainer& nodes, std::vector<NodeIndex>&);

        std::mt19937 randomEngine_;
        std::size_t maximumTreeSize_;
    };

    class BNTGPDebloatMutationIBP : public ABNTGPDebloatMutation
    {
    public:
        BNTGPDebloatMutationIBP(std::vector<FeatureValuesView> featureValues,
                std::mt19937 rng);
        void apply(BNTGPIndividual& individual) override;
    private:
        std::mt19937 rng_;
        std::vector<FeatureValuesView> featureValues_;
        double evaluateAllNodes(NodeIndex index, FeatureValuesView& individual, 
                                const GPTree::NodeContainer& nodes, 
                                std::vector<std::optional<double>>& nodeValues);
        void traverseTree(NodeIndex index, 
                          const GPTree::NodeContainer& nodes, 
                          const std::unordered_set<NodeIndex>& subtreesToPrune, 
                          std::unordered_set<NodeIndex>& isReachable) ;

        struct NodeImportance
        {
            NodeIndex index;
            double importance;
            bool operator<(const NodeImportance& other) const
            {
                return importance < other.importance;
            }
            bool operator>(const NodeImportance& other) const
            {
                return importance > other.importance;
            }
            bool operator==(const NodeImportance& other) const
            {
                return importance == other.importance;
            }
        };
    };

    class BNTGPDebloatMutationPBP : public ABNTGPDebloatMutation
    {
        using TreeValues = std::vector<double>;
    public:
        BNTGPDebloatMutationPBP(std::vector<FeatureValuesView> features,
                                const double acceptablePValue_, 
                                const int numberOfPermutations_,
                                std::mt19937 rng);
        void apply(BNTGPIndividual& individual) override;
        enum class NodeState { UNTESTED, TESTING, FAILED, PRUNED };
    private:
        void initalizePruning(NodeIndex rootIndex, 
                              const GPTree::NodeContainer& nodes, 
                              std::vector<NodeState>& nodesState,
                              TreeValues& nodesExpectedValues, 
                              TreeValues& unprunedTreeValues);
        void findSubtreesToPrune(NodeIndex rootIndex,
                                 const GPTree::NodeContainer& nodes,
                                 TreeValues unprunedTreeValues, 
                                 const TreeValues& nodesExpectedValues, 
                                 std::vector<NodeState>& nodesState);
        double runPermutationTest(TreeValues prunedTreeValues,
                                  TreeValues unprunedTreeValues);
        double treeEvaluatePrune(NodeIndex index, 
                                 FeatureValuesView individual,
                                 const GPTree::NodeContainer& nodes, 
                                 std::vector<NodeState>& nodeStates,
                                 const TreeValues& expectedValues);
        double treeEvaluateAccumulate(NodeIndex index, 
                                     FeatureValuesView individual,
                                     const GPTree::NodeContainer& nodes, 
                                     TreeValues& accumulator);
        bool findNodeAndSetStateTo(NodeState stateToFind,
                                   NodeState stateToSet,
                                   NodeIndex index, 
                                   const GPTree::NodeContainer& nodes, 
                                   std::vector<NodeState>& nodeStates);
        class ShuffledCashe
        {
            public:
                ShuffledCashe(std::mt19937 rng);
                bool valid(std::size_t size, std::size_t permutations) const;
                void generate(std::size_t size, std::size_t permutations);
                const std::vector<size_t>& get(size_t index) const;
            private:
                std::mt19937 rng_;
                std::vector<std::vector<size_t>> cashe_ = {};
        };
        ShuffledCashe shuffledCashe_;
        std::vector<FeatureValuesView> featuresForTests_;
        const int numberOfPermutations_;
        std::mt19937 rng_;
        const double acceptablePValue_;
    };

}
