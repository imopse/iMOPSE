#include <catch2/catch_test_macros.hpp>
#include "GPTreeUtils.hpp"
#include "method/methods/MO/BNTGP/gp/GPTree.hpp"
#include "method/methods/MO/BNTGP/gp/GPTypes.hpp"

namespace bntgp::gp
{
TEST_CASE("Simple tree parsed by GPTreeExpressionParser")
{
    const std::string& testExpression = TestExpressions::simple;
    bntgp::gp::GPTreeExpressionParser parser(testExpression);

    auto tree = parser.getTree();
    REQUIRE(tree);
    REQUIRE(tree.value().nodeCount() == 6);

    std::vector<GPNode> nodes = tree.value().nodes();
    NodeIndex rootIndex = tree.value().rootIndex();

    const GPNode& rootNode = nodes.at(rootIndex);
    INFO("RootIndex: " + std::to_string(rootIndex));
    REQUIRE(rootNode.kind == NodeKind::BINARY);
    REQUIRE(rootNode.binaryOperation == BinaryOp::DIV);
    
    INFO("Root node left: " + std::to_string(rootNode.left));
    INFO("Root node right: " + std::to_string(rootNode.right));
    const GPNode& nodeL = nodes.at(rootNode.left);
    const GPNode& nodeR = nodes.at(rootNode.right);

    REQUIRE(nodeL.kind == NodeKind::CONST);
    REQUIRE(nodeL.constant - 1.0 < 0.01);

    REQUIRE(nodeR.kind == NodeKind::BINARY);
    REQUIRE(nodeR.binaryOperation == BinaryOp::ADD);

    INFO("Right node left: " + std::to_string(nodeR.left));
    INFO("Right node right: " + std::to_string(nodeR.right));
    const GPNode& nodeRL = nodes.at(nodeR.left);
    const GPNode& nodeRR = nodes.at(nodeR.right);

    REQUIRE(nodeRL.kind == NodeKind::FEATURE);
    REQUIRE(nodeRL.feature == FeatureId::DURATION);

    REQUIRE(nodeRR.kind == NodeKind::UNARY);
    REQUIRE(nodeRR.unaryOperation == UnaryOp::NEG);

    INFO("Right node right node left: " + std::to_string(nodeRR.left));
    const GPNode& nodeRRL = nodes.at(nodeRR.left);
    
    REQUIRE(nodeRRL.kind == NodeKind::FEATURE);
    REQUIRE(nodeRRL.feature == FeatureId::CHEAPEST_COST_NOW);
}

TEST_CASE("Tree comparator areEqual tests", "[GPTreeComparator]")
{
    SECTION("Comparing two identical simple trees")
    {
        const std::string& testExpression = TestExpressions::simple;
        bntgp::gp::GPTreeExpressionParser parser(testExpression);
        auto tree1 = parser.getTree();
        REQUIRE(tree1);
        auto tree2 = parser.getTree();
        REQUIRE(tree2);
        REQUIRE(GPTreeComparator::areEqual(tree1.value(), tree2.value()));
    }

    SECTION("Comparing two completely different trees")
    {
        const std::string& testExpression1 = TestExpressions::size51;
        bntgp::gp::GPTreeExpressionParser parser1(testExpression1);
        auto tree1 = parser1.getTree();
        REQUIRE(tree1);

        const std::string& testExpression2 = TestExpressions::size129;
        bntgp::gp::GPTreeExpressionParser parser2(testExpression2);
        auto tree2 = parser2.getTree();
        REQUIRE(tree2);

        REQUIRE_FALSE(GPTreeComparator::areEqual(tree1.value(), tree2.value()));
    }

    SECTION("Comparing two trees with one different binary operation")
    {
        std::string testExpression1 = "ADD(MUL(DUR,REQ),DIV(NEG(AVAIL),CHEAP))";
        bntgp::gp::GPTreeExpressionParser parser1(testExpression1);
        auto tree1 = parser1.getTree();
        REQUIRE(tree1);

        std::string testExpression2 = "ADD(MUL(DUR,REQ),ADD(NEG(AVAIL),CHEAP))";
        bntgp::gp::GPTreeExpressionParser parser2(testExpression2);
        auto tree2 = parser2.getTree();
        REQUIRE(tree2);

        REQUIRE_FALSE(GPTreeComparator::areEqual(tree1.value(), tree2.value()));
    }

    SECTION("Comparing two trees with slightly different structure peration")
    {
        std::string testExpression1 = "ADD(MUL(DUR,REQ),DIV(NEG(AVAIL),CHEAP))";
        bntgp::gp::GPTreeExpressionParser parser1(testExpression1);
        auto tree1 = parser1.getTree();
        REQUIRE(tree1);

        std::string testExpression2 = "ADD(MUL(DUR,REQ),NEG(DIV(AVAIL,CHEAP)))";
        bntgp::gp::GPTreeExpressionParser parser2(testExpression2);
        auto tree2 = parser2.getTree();
        REQUIRE(tree2);

        REQUIRE_FALSE(GPTreeComparator::areEqual(tree1.value(), tree2.value()));
    }
    
}
} // namespace bntgp::gp
