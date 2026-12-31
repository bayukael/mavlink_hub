#pragma once

#include "manager/types/AgentPlanEntry.h"
#include "manager/types/MavlinkEndpointPlanEntry.h"
#include "manager/types/UserPlanPolicy.h"

#include <string>
#include <unordered_map>

namespace pendarlab::app::mavlink_hub
{
  /// A declarative description of a desired system state: a set of MAVLink endpoints and
  /// agents to bring up, together with the policy governing how validation failures are
  /// handled during execution. Maps are keyed by the endpoint/agent name.
  struct UserPlan {
    std::unordered_map<std::string, MavlinkEndpointPlanEntry> endpoint_list;
    std::unordered_map<std::string, AgentPlanEntry> agent_list;
    UserPlanPolicy policy;
  };
} // namespace pendarlab::app::mavlink_hub
