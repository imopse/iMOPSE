#pragma once

#include "FeatureValues.hpp"
#include "GPTree.hpp"
#include <cmath>

namespace bntgp::gp
{
    [[nodiscard]]
    double evaluateTree(
        const GPTree& tree,
        const FeatureValuesView& featureValues
    ) noexcept;

    template<typename Recurse>
    [[nodiscard]]
    double evaluateNode(NodeIndex index, 
                        FeatureValuesView individual,
                        const GPTree::NodeContainer& nodes,
                        Recurse recurse)
    {
        static constexpr double ProtectedDivisionEpsilon = 1.0e-9;

        const GPNode& node = nodes.at(index);
        double nodeValue;
        switch (node.kind)
        {
            case NodeKind::CONST:
                nodeValue = node.constant;
                break;
            case NodeKind::FEATURE:
                nodeValue = individual[node.feature];
                break;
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
                        nodeValue = std::fabs(rightValue) < ProtectedDivisionEpsilon 
                            ? leftValue 
                            : leftValue / rightValue;
                        break;
                    case BinaryOp::MIN:
                        nodeValue = std::min(leftValue, rightValue); 
                        break;
                    case BinaryOp::MAX:
                        nodeValue = std::max(leftValue, rightValue); 
                        break;
                }
                break;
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
                        nodeValue = std::fabs(childValue);
                        break;
                }
                break;
            }
        }
        return nodeValue;
    }
}
