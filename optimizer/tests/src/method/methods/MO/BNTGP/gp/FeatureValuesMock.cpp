#include "FeatureValuesMock.hpp"
#include <method/methods/MO/BNTGP/gp/FeatureValues.hpp>
#include <method/methods/MO/BNTGP/gp/GPTypes.hpp>

#include <string>
#include <sstream>
#include <vector>
#include <stdexcept>

std::vector<std::pair<bntgp::gp::TaskFeatureValues, bntgp::gp::ResourceFeatureValues>> FeatureCsvParser::parse(
        const std::string& csv)
    {
        std::istringstream input(csv);

        std::string line;

        if (!std::getline(input, line))
            throw std::runtime_error("CSV is empty");

        const auto headers = split(line);

        std::vector<ColumnMapping> mappings;

        for (const auto& header : headers)
        {
            mappings.push_back(resolve(header));
        }

        std::vector<std::pair<bntgp::gp::TaskFeatureValues, bntgp::gp::ResourceFeatureValues>> result;

        std::size_t lineNumber = 1;

        while (std::getline(input, line))
        {
            ++lineNumber;

            if (line.empty())
                continue;

            const auto values = split(line);

            if (values.size() != mappings.size())
            {
                throw std::runtime_error(
                    "Invalid column count at line " +
                    std::to_string(lineNumber));
            }

            ParsedFeatures features;

            for (std::size_t i = 0; i < values.size(); ++i)
            {
                const double value = std::stod(values[i]);

                const auto& mapping = mappings[i];

                if (mapping.isTask)
                {
                    features.taskValues[mapping.id] = value;
                }
                else
                {
                    features.resourceValues[mapping.id] = value;
                }
            }

            result.push_back(std::make_pair(features.taskValues, features.resourceValues));;
        }

        return std::move(result);
    }


    std::vector<FeatureCsvParser::ColumnMapping> FeatureCsvParser::resolveMappings()
    {
        return {};
    }

    FeatureCsvParser::ColumnMapping FeatureCsvParser::resolve(const std::string& header)
    {
        static const std::unordered_map<
            std::string,
            ColumnMapping
        > mapping = {

            // Task features
            {"DURATION", {bntgp::gp::FeatureId::DURATION, true}},
            {"REQ_LEVEL", {bntgp::gp::FeatureId::REQ_LEVEL, true}},
            {"AVAIL_SKILL", {bntgp::gp::FeatureId::AVAIL_SKILL, true}},
            {"CRITLEN", {bntgp::gp::FeatureId::CRITLEN, true}},
            {"SLACK", {bntgp::gp::FeatureId::SLACK, true}},
            {"DESC_COUNT", {bntgp::gp::FeatureId::DESC_COUNT, true}},
            {"TASK_RELEASE_PRESSURE", {bntgp::gp::FeatureId::TASK_RELEASE_PRESSURE, true}},
            {"TASK_CRITICAL_PRESSURE", {bntgp::gp::FeatureId::TASK_CRITICAL_PRESSURE, true}},
            {"AVAIL_GAP", {bntgp::gp::FeatureId::AVAIL_GAP, true}},
            {"CHEAPEST_COST_NOW", {bntgp::gp::FeatureId::CHEAPEST_COST_NOW, true}},
            {"COST_PER_SKILL_NOW", {bntgp::gp::FeatureId::COST_PER_SKILL_NOW, true}},
            {"TASK_RES_COUNT", {bntgp::gp::FeatureId::TASK_RES_COUNT, true}},
            {"AVG_RES_COST", {bntgp::gp::FeatureId::AVG_RES_COST, true}},
            {"UNSCHED_TASKS", {bntgp::gp::FeatureId::UNSCHED_TASKS, true}},
            {"MIN_FEASIBLE_COST_NOW", {bntgp::gp::FeatureId::MIN_FEASIBLE_COST_NOW, true}},
            {"COST_REGRET_NOW", {bntgp::gp::FeatureId::COST_REGRET_NOW, true}},
            {"RES_WAGE", {bntgp::gp::FeatureId::RES_WAGE, false}},
            {"RES_SKILL_LEVEL", {bntgp::gp::FeatureId::RES_SKILL_LEVEL, false}},
            {"RES_IDLE_TIME", {bntgp::gp::FeatureId::RES_IDLE_TIME, false}},
            {"RES_CAN_START_NOW", {bntgp::gp::FeatureId::RES_CAN_START_NOW, false}},
            {"RES_UTILIZATION", {bntgp::gp::FeatureId::RES_UTILIZATION, false}},
            {"RES_WAGE_PER_LEVEL", {bntgp::gp::FeatureId::RES_WAGE_PER_LEVEL, false}},
            {"RES_ASSIGN_COST", {bntgp::gp::FeatureId::RES_ASSIGN_COST, false}},
            {"RES_ASSIGN_PREMIUM_ALL", {bntgp::gp::FeatureId::RES_ASSIGN_PREMIUM_ALL, false}},
            {"RES_RESERVE_PRESSURE", {bntgp::gp::FeatureId::RES_RESERVE_PRESSURE, false}},
            {"RES_FAMILY_MISMATCH", {bntgp::gp::FeatureId::RES_FAMILY_MISMATCH, false}},
            {"RES_FUTURE_BRANCH_FIT", {bntgp::gp::FeatureId::RES_FUTURE_BRANCH_FIT, false}},
            {"RES_BOTTLENECK_PRESERVATION", {bntgp::gp::FeatureId::RES_BOTTLENECK_PRESERVATION, false}},
            {"RES_SPECIALIST_MISUSE", {bntgp::gp::FeatureId::RES_SPECIALIST_MISUSE, false}},
            {"RES_RELATIVE_WAGE", {bntgp::gp::FeatureId::RES_RELATIVE_WAGE, false}}
        };

        const auto it = mapping.find(header);

        if (it == mapping.end())
        {
            throw std::runtime_error(
                "Unknown feature: " + header);
        }

        return it->second;
    }

    std::vector<std::string> FeatureCsvParser::split(
        const std::string& line)
    {
        std::vector<std::string> result;
        std::stringstream ss(line);
        std::string token;

        while (std::getline(ss, token, ','))
        {
            result.push_back(token);
        }

        return result;
    }
