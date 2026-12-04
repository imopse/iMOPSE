#include "GPTreeUtils.hpp"
#include "method/methods/MO/BNTGP/gp/GPTree.hpp"
#include "method/methods/MO/BNTGP/gp/GPTypes.hpp"
#include <method/methods/MO/BNTGP/gp/GPTreeEvaluator.hpp>
#include <numeric>
#include <stdexcept>
#include <string>
#include <iostream>

namespace bntgp::gp
{
    GPTreeExpressionParser::GPTreeExpressionParser(const std::string& input) : input_(input) {}

    bool GPTreeExpressionParser::consume(char c)
    {
        if (position_ < input_.size() && input_[position_] == c) 
        {
            ++position_;
            return true;
        }
        return false;
    }

    std::string GPTreeExpressionParser::parseToken()
    {
        size_t start = position_;

        while (position_ < input_.size()) 
        {
            char c = input_[position_];

            if (c == '(' || c == ')' || c == ',' ) 
            {
                break;
            }
            ++position_;
        }

        if (start == position_) 
        {
            throw std::runtime_error("Expected token at position_ " + std::to_string(position_));
        }

        return input_.substr(start, position_ - start);
    }

    NodeIndex GPTreeExpressionParser::parseExpression()
    {
        std::string token = parseToken();
        NodeKind nodeKind;
        if ( keyToNodeTypeMapping.count(token) > 0 )
        {
            nodeKind = keyToNodeTypeMapping.at(token);
        }
        else if (token.find(".") != std::string::npos)
        {
            nodeKind = NodeKind::CONST;
        }
        else 
        {
            nodeKind = NodeKind::FEATURE;
        }

        nodes_.push_back(GPNode());
        NodeIndex index = nodes_.size() - 1;
        nodes_[index].kind = nodeKind;

        switch (nodeKind)
        {
            case NodeKind::CONST:
                nodes_[index].constant = std::stod(token);
                return index;

            case NodeKind::FEATURE:
                if (featureIdMap.count(token) == 0)
                {
                    throw std::runtime_error("Unknown feature: " + token);
                }
                nodes_[index].feature = featureIdMap.at(token);
                break;

            case NodeKind::UNARY:
            {
                nodes_[index].unaryOperation = unaryOpMap.at(token);
                if (!consume('('))
                {
                    throw std::runtime_error("Expected '(' after " + token);
                }
                nodes_[index].left = parseExpression();
                if (!consume(')'))
                {
                    throw std::runtime_error("Expected ')' after " + token);
                }
                break;
            }
            case NodeKind::BINARY:
                if (!consume('('))
                {
                    throw std::runtime_error("Expected '(' after " + token);
                }
                nodes_[index].binaryOperation = binaryOpMap.at(token);
                nodes_[index].left = parseExpression();
                if (!consume(','))
                {
                    throw std::runtime_error("Expected ',' after " + token);
                }
                nodes_[index].right = parseExpression();
                if (!consume(')'))
                {
                    throw std::runtime_error("Expected ')' after " + token);
                }
                break;
        }
        return index;
    }

    std::optional<GPTree> GPTreeExpressionParser::getTree()
    {
        if (parsedTree.has_value())
        {
            return parsedTree;
        }
        NodeIndex rootIndex;
        try 
        {
            rootIndex = parseExpression();
        }
        catch(std::runtime_error e)
        {
            std::cerr << e.what() << std::endl;
            return std::nullopt;
        }
        parsedTree = GPTree{ nodes_, rootIndex };
        return GPTree{ std::move(nodes_), rootIndex };
    }

    bool GPTreeComparator::areEqual(const GPTree& originalTree, const GPTree& prunedTree)
    {
        return areEqual(originalTree.rootIndex(), originalTree.nodes(), prunedTree.rootIndex(), prunedTree.nodes());
    }   
    bool GPTreeComparator::areEqual(NodeIndex originalIndex, const GPTree::NodeContainer& originalNodes, NodeIndex prunedIndex, const GPTree::NodeContainer& prunedNodes)
    {
        if (originalIndex >= originalNodes.size() || prunedIndex >= prunedNodes.size())
        {
            return false;
        }

        const GPNode& originalNode = originalNodes.at(originalIndex);
        const GPNode& prunedNode = prunedNodes.at(prunedIndex);

        if (prunedNode.kind == NodeKind::FEATURE || prunedNode.kind == NodeKind::CONST)
        {
            return true;
        }
        if (originalNode.kind != prunedNode.kind)
        {
            return false;
        }
        switch (originalNode.kind)
        {
            case NodeKind::FEATURE:
                return true;

            case NodeKind::CONST:
                return true;

            case NodeKind::UNARY:
                return originalNode.unaryOperation == prunedNode.unaryOperation 
                    && areEqual(originalNode.left, originalNodes, prunedNode.left, prunedNodes);

            case NodeKind::BINARY:
                return originalNode.binaryOperation == prunedNode.binaryOperation
                    && areEqual(originalNode.left, originalNodes, prunedNode.left, prunedNodes)
                    && areEqual(originalNode.right, originalNodes, prunedNode.right, prunedNodes);
        }
        return false;
    }

    double GPTreeComparator::calculateDifference(const GPTree& tree1, const GPTree& tree2, 
            const std::vector<FeatureValuesView>& featureValues,
            std::vector<double>& tree1Values, std::vector<double>& tree2Values)
    {
        constexpr double ProtectedDivisionEpsilon = 1.0e-9;

        for (const FeatureValuesView& feature : featureValues)
        {
            double value1 = evaluateTree(tree1, feature);
            double value2 = evaluateTree(tree2, feature);
            tree1Values.push_back(value1);
            tree2Values.push_back(value2);
        }
        double mean1 = std::accumulate(tree1Values.begin(), tree1Values.end(), 0.0) / tree1Values.size();
        double mean2 = std::accumulate(tree2Values.begin(), tree2Values.end(), 0.0) / tree2Values.size();
        return std::fabs(mean2) <
            ProtectedDivisionEpsilon
            ? std::fabs(mean1 - mean2)
            : std::fabs(mean1 - mean2) / mean1;
    }
}

