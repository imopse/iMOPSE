#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <method/methods/MO/BNTGP/gp/FeatureValues.hpp>
#include <method/methods/MO/BNTGP/operators/mutation/GPTreeDebloatMutation.hpp>
#include <method/methods/MO/BNTGP/logging/BNTGPFullTreeTraceLogger.hpp>

#include "../../gp/FeatureValuesMock.hpp"
#include "../../gp/GPTreeUtils.hpp"
#include "method/methods/MO/BNTGP/core/BNTGPIndividual.hpp"
#include <iostream>

namespace bntgp::gp
{

TEST_CASE("Main debloat tests", "[debloat-main]")
{

    static int changedTreesMSP = 0;
    static int changedTreesPBP = 0;
    static int changedTreesIBP = 0;
    static int iterationMSP = 0;
    static int iterationPBP = 0;
    static int iterationIBP = 0;
    static int iteration = 0;
    iteration++;

    const auto& featuresInput = GENERATE(Catch::Generators::as<std::string>{}, 
                                         stringFeatureSet10, 
                                         stringFeatureSet10_2, 
                                         stringFeatureSet15, 
                                         stringFeatureSet35);
    const auto& treeInput = GENERATE(Catch::Generators::as<std::string>{}, 
                                     TestExpressions::size51, 
                                     TestExpressions::size129, 
                                     TestExpressions::size165, 
                                     TestExpressions::size254);
    auto tree = GPTreeExpressionParser(treeInput).getTree();
    auto featuresData = FeatureCsvParser::parse(featuresInput);
    std::vector<FeatureValuesView> features;
    for (const auto& [taskValues, resourceValues] : featuresData)
    {
        features.emplace_back(taskValues, resourceValues);
    }

    REQUIRE(tree.has_value());
    std::mt19937 rng(0);
    std::size_t maxNodeCount = 3 * tree.value().nodeCount() / 4;
    double pValue = 0.2;
    std::size_t permutationsNumber = features.size() > 500 ? 500 : 5000;

    INFO("Original tree node count: " << tree.value().nodeCount());
    INFO("Features data size: " << features.size());
    INFO("Original tree expression: " << treeExpression(tree.value()));
    SECTION("MSP")
    {
        BNTGPIndividual individual(tree.value());
        BNTGPDebloatMutationMSP mutation(rng, maxNodeCount);
        mutation.apply(individual);
        INFO("MSP tree expression: " << treeExpression(individual.tree()));
        REQUIRE(individual.tree().nodeCount() <= maxNodeCount);
        REQUIRE(individual.tree().nodeCount() > 0);
        REQUIRE(individual.tree().isStructurallySound());
        REQUIRE(GPTreeComparator::areEqual(tree.value(), individual.tree()));
        std::cout << " MSP tree node count: " << tree.value().nodeCount() << " -> " << individual.tree().nodeCount() << std::endl;
        std::vector<double> valuesUnpruned;
        std::vector<double> valuesPruned;
        double difference = GPTreeComparator::calculateDifference(tree.value(), individual.tree(), features, valuesUnpruned, valuesPruned);
        INFO("MSP tree difference: " << difference);
        std::cout << " MSP tree difference: " << difference << std::endl;
        if (individual.tree().nodeCount() < tree.value().nodeCount())
        {
            changedTreesMSP++;
            iterationMSP++;
        }
        INFO("Changed trees MSP: " << changedTreesMSP);
        INFO("Iteration MSP: " << iterationMSP);
        REQUIRE(changedTreesMSP >= iterationMSP);
    }
    SECTION("PBP")
    {
        BNTGPIndividual individual(tree.value());
        BNTGPDebloatMutationPBP mutation(features, pValue, permutationsNumber, rng);
        mutation.apply(individual);
        INFO("PBP tree expression: " << treeExpression(individual.tree()));
        REQUIRE(individual.tree().nodeCount() <= tree.value().nodeCount());
        REQUIRE(individual.tree().nodeCount() > 0);
        REQUIRE(individual.tree().isStructurallySound());
        REQUIRE(GPTreeComparator::areEqual(tree.value(), individual.tree()));
        std::cout << " PBP tree node count: " << tree.value().nodeCount() << " -> " << individual.tree().nodeCount() << std::endl;
        std::vector<double> valuesUnpruned;
        std::vector<double> valuesPruned;
        double difference = GPTreeComparator::calculateDifference(tree.value(), individual.tree(), features, valuesUnpruned, valuesPruned);
        std::cout << " PBP tree difference: " << difference << std::endl;
        if (individual.tree().nodeCount() < tree.value().nodeCount())
        {
            changedTreesPBP++;
            iterationPBP++;
        }
        INFO("Changed trees PBP: " << changedTreesPBP);
        REQUIRE(changedTreesPBP >= 3 * iterationPBP / 4);
    }
    SECTION("IBP")
    {
        BNTGPIndividual individual(tree.value());
        BNTGPDebloatMutationIBP mutation(features, rng);
        mutation.apply(individual);
        INFO("IBP tree expression: " << treeExpression(individual.tree()));
        REQUIRE(individual.tree().nodeCount() <= tree.value().nodeCount());
        REQUIRE(individual.tree().nodeCount() > 0);
        REQUIRE(individual.tree().isStructurallySound());
        REQUIRE(GPTreeComparator::areEqual(tree.value(), individual.tree()));
        std::cout << " IBP tree node count: " << tree.value().nodeCount() << " -> " << individual.tree().nodeCount() << std::endl;
        std::vector<double> valuesUnpruned;
        std::vector<double> valuesPruned;
        double difference = GPTreeComparator::calculateDifference(tree.value(), individual.tree(), features, valuesUnpruned, valuesPruned);
        std::cout << " IBP tree difference: " << difference << std::endl;
        if (individual.tree().nodeCount() < tree.value().nodeCount())
        {
            changedTreesIBP++;
            iterationIBP++;
        }
        INFO("Changed trees IBP: " << changedTreesIBP);
        REQUIRE(changedTreesIBP >= 3 * iterationIBP / 4);
    }
    std::cout << "Main debloat test: [ " << iteration << "/" << 4 * 4 * 3 << "]" << std::endl;
}

TEST_CASE("Main MSP test", "[MSP-main]")
{
    auto tree = GPTreeExpressionParser(TestExpressions::size129).getTree();
    REQUIRE(tree.has_value());
    BNTGPIndividual individual(tree.value());
    BNTGPDebloatMutationMSP mutation(std::mt19937(0), 100);
    mutation.apply(individual);
    REQUIRE(individual.tree().nodeCount() <= 100);

}

TEST_CASE("Simple IBP test", "[IBP-simple]")
{
    std::vector<std::pair<bntgp::gp::TaskFeatureValues, bntgp::gp::ResourceFeatureValues>> featuresData = FeatureCsvParser::parse(stringFeatureSet10);
    std::vector<FeatureValuesView> features;
    for (const auto& [taskValues, resourceValues] : featuresData)
    {
        features.emplace_back(taskValues, resourceValues);  
    }
    REQUIRE(features.size() > 0);
    auto tree = GPTreeExpressionParser(TestExpressions::simple).getTree();
    REQUIRE(tree.has_value());
    BNTGPIndividual individual(tree.value());
    BNTGPDebloatMutationIBP mutation(features, std::mt19937(0));
    mutation.apply(individual);
    REQUIRE(individual.tree().nodeCount() < 129);

}

TEST_CASE("Main IBP test", "[IBP-main]")
{
    std::vector<std::pair<bntgp::gp::TaskFeatureValues, bntgp::gp::ResourceFeatureValues>> featuresData = FeatureCsvParser::parse(stringFeatureSet10_2);
    std::vector<FeatureValuesView> features;
    for (const auto& [taskValues, resourceValues] : featuresData)
    {
        features.emplace_back(taskValues, resourceValues);  
    }
    REQUIRE(features.size() > 0);
    auto tree = GPTreeExpressionParser(TestExpressions::size165).getTree();
    REQUIRE(tree.has_value());
    BNTGPIndividual individual(tree.value());
    BNTGPDebloatMutationIBP mutation(features, std::mt19937(0));
    mutation.apply(individual);
    REQUIRE(individual.tree().nodeCount() < 129);
}

TEST_CASE("Main PBP test", "[PBP-main]")
{
    std::vector<std::pair<bntgp::gp::TaskFeatureValues, bntgp::gp::ResourceFeatureValues>> featuresData = FeatureCsvParser::parse(stringFeatureSet10_2);
    std::vector<FeatureValuesView> features;
    for (const auto& [taskValues, resourceValues] : featuresData)
    {
        features.emplace_back(taskValues, resourceValues);  
    }
    REQUIRE(features.size() > 0);
    auto tree = GPTreeExpressionParser(TestExpressions::size129).getTree();
    REQUIRE(tree.has_value());
    BNTGPIndividual individual(tree.value());
    const double threshold = 0.015;
    const std::size_t permutationsNumber = 1'000;
    BNTGPDebloatMutationPBP mutation(features, threshold, permutationsNumber, std::mt19937(0));
    mutation.apply(individual);
    REQUIRE(individual.tree().nodeCount() < 129);
}

}

