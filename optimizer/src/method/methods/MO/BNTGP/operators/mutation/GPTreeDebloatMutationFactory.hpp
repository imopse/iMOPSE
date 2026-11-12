#pragma once

#include "method/methods/MO/BNTGP/config/BNTGPParameters.hpp"
#include "method/methods/MO/BNTGP/operators/mutation/GPTreeDebloatMutation.hpp"

namespace bntgp::gp
{

    class BNTGPDebloatMutationFactory final
    {
    public:
        static ABNTGPDebloatMutation * CreateMutation(const DebloatParameters& parameters);
    };
}
