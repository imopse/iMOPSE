#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include "FeatureValuesMock.hpp"


namespace bntgp::gp
{
TEST_CASE("FeatureCsvParser::parse() parses CSV correctly", "[FeatureCsvParser]")
{
    std::vector<std::pair<bntgp::gp::TaskFeatureValues, bntgp::gp::ResourceFeatureValues>> featureValues;
    REQUIRE_NOTHROW(featureValues = FeatureCsvParser::parse(stringFeatureSet10));

    INFO("Parsed " << featureValues.size() << " feature values from CSV.");
    REQUIRE(featureValues.size() == 63U);

    for (const auto& features : featureValues)
    {
        bntgp::gp::FeatureValuesView view(features.first, features.second);
        for (std::uint8_t i = static_cast<std::uint8_t>(FeatureId::DURATION); 
                i < static_cast<std::uint8_t>(FeatureId::COUNT); ++i)
        {
            const auto feature = static_cast<FeatureId>(i);
            INFO(">" << int(i) << ":" << view[feature]);
            REQUIRE(view[feature] >= 0.0);
        }
    }
}

}

