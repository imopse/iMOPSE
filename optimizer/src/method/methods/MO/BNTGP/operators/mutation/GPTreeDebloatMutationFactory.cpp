#include "GPTreeDebloatMutation.hpp"
#include "GPTreeDebloatMutationFactory.hpp"

#include <stdexcept>
#include <random>
#include <sstream>
#include <stdexcept>
#include <vector>
#include "GPTreeDebloatMutationFactory.hpp"

namespace bntgp::gp
{
    ABNTGPDebloatMutation * BNTGPDebloatMutationFactory::CreateMutation(const DebloatParameters& parameters)
    {
        switch (parameters.type)
        {
            case BNTGPDebloatMutationType::NONE:
                return nullptr;
            case BNTGPDebloatMutationType::MSP:
            {
                assert(parameters.maximumTreeSize.has_value());
                assert(parameters.rng.has_value());
                return new BNTGPDebloatMutationMSP(parameters.rng.value(),
                                                   parameters.maximumTreeSize.value());
            }
            case BNTGPDebloatMutationType::IBP:
            {
                assert(parameters.featureValues.has_value());
                assert(parameters.rng.has_value());
                return new BNTGPDebloatMutationIBP(std::move(parameters.featureValues.value()),
                                                   parameters.rng.value());
            }
            case BNTGPDebloatMutationType::PBP:
            {
                assert(parameters.featureValues.has_value());
                assert(parameters.acceptablePValue.has_value());
                assert(parameters.numberOfPermutations.has_value());
                assert(parameters.rng.has_value());
                return new BNTGPDebloatMutationPBP(std::move(parameters.featureValues.value()), 
                                                   parameters.acceptablePValue.value(),
                                                    parameters.numberOfPermutations.value(),
                                                   parameters.rng.value());
            }
            default:
            {
                std::ostringstream oss;
                oss << "Error in " << __FUNCTION__ << ": Unsuported debloat mutation type";
                throw std::runtime_error(oss.str());
            }
        }
    }
}
