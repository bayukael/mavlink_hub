#pragma once

#include <string>
#include <unordered_map>

namespace pendarlab::app::mavlink_hub
{
  /// The type of every registered agent and endpoint, keyed by name.
  ///
  /// An agent's type is the registry key (e.g. \c gz_agent, \c heartbeat_generator) it
  /// was created from; it is recorded when the agent is added and is not changed by a
  /// later reconfiguration. An endpoint's type is the transport (e.g. \c udp, \c serial)
  /// it last connected with, so it is kept after a disconnect; an endpoint that has
  /// never connected reports "-".
  struct AgentAndEndpointTypeList {
    std::unordered_map<std::string, std::string> agent_type;
    std::unordered_map<std::string, std::string> endpoint_type;
  };
} // namespace pendarlab::app::mavlink_hub
