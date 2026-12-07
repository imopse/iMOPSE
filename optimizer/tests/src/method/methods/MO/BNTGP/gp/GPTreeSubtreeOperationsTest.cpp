#include <catch2/catch_test_macros.hpp>
#include "GPTreeUtils.hpp"
#include "method/methods/MO/BNTGP/config/BNTGPParameters.hpp"
#include "method/methods/MO/BNTGP/gp/GPTree.hpp"
#include "method/methods/MO/BNTGP/gp/GPTypes.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeSubtreeOperations.hpp"

namespace bntgp::gp
{
TEST_CASE("Pruning one subtree in a small subtree")
{

    const std::string& testExpression = TestExpressions::simple;
    GPTreeExpressionParser parser(testExpression);
    auto potenialTree = parser.getTree();

    REQUIRE(potenialTree);

    GPTree tree = potenialTree.value();

    REQUIRE(tree.nodes().at(2).kind == NodeKind::BINARY);
    REQUIRE(tree.nodes().at(2).binaryOperation == BinaryOp::ADD);

    GPNode replacement;
    replacement.kind = NodeKind::CONST;
    replacement.constant = 0.5;
    GPTreeSubtreeOperations subtreeOperations;
    GPTree prunedTree = subtreeOperations.pruneSubtree(tree, { 2 }, { replacement });
    
    REQUIRE(prunedTree.nodeCount() == 3);

    const std::vector<GPNode> nodes = prunedTree.nodes();
    const NodeIndex rootIndex = prunedTree.rootIndex();
    const GPNode & rootNode = nodes.at(rootIndex);

    REQUIRE(nodes.at(rootNode.left).kind == NodeKind::CONST);
    REQUIRE(nodes.at(rootNode.left).constant - 1.0 < 0.01);

    REQUIRE(nodes.at(rootNode.right).kind == NodeKind::CONST);
    REQUIRE(nodes.at(rootNode.right).constant - 0.5 < 0.01);
}

TEST_CASE("Prune single subtree in a big tree")
{
    const std::string& testExpression = TestExpressions::size51;
    GPTreeExpressionParser parser(testExpression);
    auto potenialTree = parser.getTree();

    REQUIRE(potenialTree);

    GPTree tree = potenialTree.value();


    const NodeIndex pruneIndex = 10;
    const std::int32_t prunedNodesCount = 22;

    REQUIRE(tree.nodes().at(pruneIndex).kind == NodeKind::BINARY);
    REQUIRE(tree.nodes().at(pruneIndex).binaryOperation == BinaryOp::MUL);

    GPNode replacement;
    replacement.kind = NodeKind::CONST;
    replacement.constant = 0.5;
    GPTreeSubtreeOperations subtreeOperations;
    GPTree prunedTree = subtreeOperations.pruneSubtree(tree, { pruneIndex }, { replacement } );

    REQUIRE(tree.nodeCount() - prunedTree.nodeCount() == prunedNodesCount);
}

} // namespace bntgp::gp
