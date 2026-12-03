#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include "../gp/GPFeatureMask.hpp"
#include "method/methods/MO/BNTGP/gp/FeatureValues.hpp"

namespace bntgp
{
    struct EvolutionParameters final
    {
        std::size_t populationSize{ 50U };
        std::size_t generationCount{ 2000U };
        int tournamentSize{ 2 };
    };

    struct VariationParameters final
    {
        double crossoverProbability{ 0.60 };
        double parameterMutationProbability{ 0.01 };
        double structuralMutationProbability{ 0.01 };
        std::string debloatMutationArguments { "" };
    };

    enum class BNTGPDebloatMutationType
    {
        NONE = 0,
        MSP,
        IBP,
        PBP
    };
    
    struct DebloatParameters final
    {
        BNTGPDebloatMutationType type{ BNTGPDebloatMutationType::NONE };
        std::optional<std::size_t> maximumTreeSize{ std::nullopt };
        std::optional<std::vector<gp::FeatureValuesView>> featureValues{ std::nullopt };
        std::optional<int> numberOfPermutations{ std::nullopt };
        std::optional<double> acceptablePValue{ std::nullopt };
        std::optional<std::mt19937> rng{ std::nullopt };
    };

    struct TreeParameters final
    {
        int maximumDepth{ 8 };
        bool softDepthEnabled{ true };
        int softDepthFreeEdges{ 9 };
        double softDepthMakespanPenalty{ 40.0 };
        double softDepthCostPenalty{ 1596.0 };
    };

    struct NodeStatisticsLoggerParameters final
    {
        bool enabled{ false };
        std::size_t samplingInterval{ 25U };
        bool useArchive{ false };
    };

    struct ParetoLineageLoggerParameters final
    {
        bool enabled{ false };

        std::size_t samplingInterval{ 1U };

        bool acceptedOnly{ false };

        bool logArchiveDeltas{ true };

        std::size_t streamBufferSizeBytes{ 1024U * 1024U };
    };

    struct ObjectiveStnLoggerParameters final
    {
        bool enabled{ false };

        std::size_t streamBufferSizeBytes{ 1024U * 1024U };
    };

    struct FullTreeTraceLoggerParameters final
    {
        bool enabled{ false };

        std::size_t streamBufferSizeBytes{ 8U * 1024U * 1024U };
    };

    struct LoggingParameters final
    {
        bool enabled{ true };

        NodeStatisticsLoggerParameters nodeStatistics{};
        ParetoLineageLoggerParameters paretoLineage{};
        ObjectiveStnLoggerParameters objectiveStn{};
        FullTreeTraceLoggerParameters fullTreeTrace{};
    };

    struct BNTGPParameters final
    {
        EvolutionParameters evolution{};
        VariationParameters variation{};
        DebloatParameters debloat{};
        TreeParameters tree{};
        gp::GPFeatureMask enabledFeatures{ gp::r23GPFeatures() };
        LoggingParameters logging{};

        std::optional<std::uint64_t> seedOverride{};
    };
}
