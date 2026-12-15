#pragma once

#include "app/types/AppConfig.h"
#include "app/types/LibList.h"
#include "manager/types/AgentAndEndpointTypeList.h"
#include "manager/types/ExecutionResultList.h"
#include "manager/types/UserPlan.h"

#include <fstream>
#include <mavlink_endpoint/MavlinkEndpointState.h>
#include <mavlink_hub_sdk/agent/AgentState.h>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace pendarlab::app::mavlink_hub::json_utils
{
  /// Parse a library list from a JSON array of {name, path, sym} objects.
  /// @return std::nullopt if the input is not an array, an entry is malformed, or a name repeats.
  std::optional<LibList> fstreamToLibList(std::ifstream& json_fstream);

  /// Parse an app config from a JSON file. Optional sections (lib lists, paths, plan flag)
  /// are only applied when present.
  /// @return std::nullopt on parse error or an invalid lib list.
  std::optional<AppConfig> fstreamToAppConfig(std::ifstream& json_fstream);

  /// Parse a user plan from a JSON file.
  /// @return std::nullopt on parse error or, under DISCARD policy, a malformed entry.
  std::optional<UserPlan> fstreamToUserPlan(std::ifstream& json_fstream);

  /// Parse a user plan from a JSON string (same semantics as fstreamToUserPlan).
  std::optional<UserPlan> stringToUserPlan(const std::string& json_str);

  /// Serialize an ExecutionResultList to a JSON string with "endpoint_plan_result" and
  /// "agent_plan_result" arrays of {name, success, messages} entries.
  std::string executionResultListToJsonString(const ExecutionResultList& list);

  /// Serialize an agent name list to a JSON string under the "agent_list" key.
  std::string agentListToJsonString(const std::vector<std::string>& list);

  /// Serialize a single agent state to a JSON string under the "agent_status" key.
  std::string agentStatusToJsonString(const pendarlab::sdk::mavlink_hub::AgentState& state);

  /// Serialize a name->agent-state map to a JSON string under the "agent_status_list" key.
  std::string agentStatusListToJsonString(const std::unordered_map<std::string, pendarlab::sdk::mavlink_hub::AgentState>& list);

  /// Serialize a single agent's report to a JSON string under the "agent_report" key.
  ///
  /// The report string is transported as-is; no format is imposed on its content.
  std::string agentReportToJsonString(const std::string& name, const std::string& report);

  /// Serialize a name->agent-report map to a JSON string under the "agent_report_list" key.
  ///
  /// Each report string is transported as-is; no format is imposed on its content.
  std::string agentReportListToJsonString(const std::unordered_map<std::string, std::string>& list);

  /// Decode an "agent_report_list" payload (the shape produced by
  /// agentReportListToJsonString) into one {name, report} pair per entry, where
  /// \c report is the agent's opaque report string, transported as-is (no format
  /// is imposed or transformed).
  ///
  /// @return std::nullopt if the payload is not valid JSON or does not match the
  ///         encoder's list-of-{name, report} shape.
  std::optional<std::vector<std::pair<std::string, std::string>>> agentReportListFromJsonString(const std::string& json_str);

  /// Serialize an endpoint name list to a JSON string under the "endpoint_list" key.
  std::string endpointListToJsonString(const std::vector<std::string>& list);

  /// Serialize the agents' and endpoints' name->type maps to a JSON string.
  ///
  /// The shape is:
  /// {
  ///   "agents":    [ { "name": "<agent name>",    "type": "<agent type>" }, ... ],
  ///   "endpoints": [ { "name": "<endpoint name>", "type": "<transport type>" }, ... ]
  /// }
  /// Both arrays are always present (possibly empty). An endpoint that has never
  /// connected carries the "-" placeholder type.
  std::string agentAndEndpointTypeListToJsonString(const AgentAndEndpointTypeList& list);

  /// Decode an "agents"/"endpoints" payload (the shape produced by
  /// agentAndEndpointTypeListToJsonString) back into the two name->type maps.
  ///
  /// @return std::nullopt if the payload is not valid JSON, is not an object with
  ///         both array keys, or any entry is not a {name, type} object of strings.
  std::optional<AgentAndEndpointTypeList> agentAndEndpointTypeListFromJsonString(const std::string& json_str);

  /// Serialize a single endpoint state to a JSON string under the "endpoint_status" key.
  std::string endpointStatusToJsonString(const pendarlab::lib::comm::MavlinkEndpointState& state);

  /// Serialize a name->endpoint-state map to a JSON string under the "endpoint_status_list" key.
  std::string endpointStatusListToJsonString(const std::unordered_map<std::string, pendarlab::lib::comm::MavlinkEndpointState>& list);

  /// Decode an "agent_status_list" payload (the shape produced by
  /// agentStatusListToJsonString) into one {name, status} pair per entry, where
  /// \c status is the lowercase string form (\c agentStateToString), matching the
  /// representation the single-status encoder produces.
  ///
  /// @return std::nullopt if the payload is not valid JSON or does not match the
  ///         encoder's list-of-{name, status} shape.
  std::optional<std::vector<std::pair<std::string, std::string>>> agentStatusListFromJsonString(const std::string& json_str);

  /// Decode an "endpoint_status_list" payload (the shape produced by
  /// endpointStatusListToJsonString) into one {name, status} pair per entry,
  /// where \c status is the lowercase string form (\c endpointStateToString).
  ///
  /// @return std::nullopt if the payload is not valid JSON or does not match the
  ///         encoder's list-of-{name, status} shape.
  std::optional<std::vector<std::pair<std::string, std::string>>> endpointStatusListFromJsonString(const std::string& json_str);

} // namespace pendarlab::app::mavlink_hub::json_utils