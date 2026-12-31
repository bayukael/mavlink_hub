#include "common/json_utils/JsonUtils.h"

#include "app/types/AppConfig.h"
#include "manager/types/MavlinkEndpointPlanEntry.h"

#include <jsoncons/json.hpp>
#include <filesystem>

using namespace jsoncons;
using MavlinkEndpointState = pendarlab::lib::comm::MavlinkEndpointState;
using AgentState = pendarlab::sdk::mavlink_hub::AgentState;

namespace pendarlab::app::mavlink_hub::json_utils
{
  std::optional<std::unordered_map<std::string, MavlinkEndpointPlanEntry>> jsonToEndpointList(const json& j, const UserPlanPolicy& policy)
  {
    // TODO: We should consider a different return value where it can show us what errors happen in parsing.
    if (!j.is_array()) { // j should be an array. If not, we don't proceed
      return std::nullopt;
    }

    std::unordered_map<std::string, MavlinkEndpointPlanEntry> endpoint_list;
    for (const auto& entry : j.array_range()) {
      if (!entry.contains("name") || !entry.contains("type") || !entry.contains("config") || !entry.contains("connect_on_create")) {
        if (policy == UserPlanPolicy::BEST_EFFORT) {
          continue;
        } else {
          return std::nullopt;
        }
      }

      if (!entry["config"].is_object()) {
        if (policy == UserPlanPolicy::BEST_EFFORT) {
          continue;
        } else {
          return std::nullopt;
        }
      }

      if (!entry["connect_on_create"].is_bool()) {
        if (policy == UserPlanPolicy::BEST_EFFORT) {
          continue;
        } else {
          return std::nullopt;
        }
      }

      std::unordered_map<std::string, std::string> config;
      for (const auto& config_entry : entry["config"].object_range()) {
        config[config_entry.key()] = config_entry.value().as_string();
      }

      const std::string& name = entry["name"].as_string();
      const std::string& type = entry["type"].as_string();
      const bool& connect_on_create = entry["connect_on_create"].as_bool();
      MavlinkEndpointPlanEntry endpoint_entry;
      endpoint_entry.type = type;
      endpoint_entry.config = config;
      endpoint_entry.connect_on_create = connect_on_create;
      endpoint_list[name] = endpoint_entry;
    }
    return endpoint_list;
  }

  std::optional<std::unordered_map<std::string, AgentPlanEntry>> jsonToAgentList(const json& j, const UserPlanPolicy& policy)
  {
    // TODO: We should consider a different return value where it can show us what errors happen in parsing.
    if (!j.is_array()) { // j should be an array. If not, we don't proceed
      return std::nullopt;
    }

    std::unordered_map<std::string, AgentPlanEntry> agent_list;
    for (const auto& entry : j.array_range()) {
      if (!entry.contains("name") || !entry.contains("type") || !entry.contains("config")) {
        if (policy == UserPlanPolicy::BEST_EFFORT) {
          continue;
        } else {
          return std::nullopt;
        }
      }

      if (!entry["config"].is_object()) {
        if (policy == UserPlanPolicy::BEST_EFFORT) {
          continue;
        } else {
          return std::nullopt;
        }
      }

      // start_on_create is optional; if present it must be a bool.
      if (entry.contains("start_on_create") && !entry["start_on_create"].is_bool()) {
        if (policy == UserPlanPolicy::BEST_EFFORT) {
          continue;
        } else {
          return std::nullopt;
        }
      }

      std::unordered_map<std::string, std::string> config;
      for (const auto& config_entry : entry["config"].object_range()) {
        config[config_entry.key()] = config_entry.value().as_string();
      }

      const std::string& name = entry["name"].as_string();
      const std::string& type = entry["type"].as_string();
      const bool start_on_create = entry.contains("start_on_create") ? entry["start_on_create"].as_bool() : false;
      AgentPlanEntry agent_entry;
      agent_entry.type = type;
      agent_entry.config = config;
      agent_entry.start_on_create = start_on_create;
      agent_list[name] = agent_entry;
    }
    return agent_list;
  }

  std::optional<LibList> jsonToLibList(const json& lib_list_json)
  {
    LibList lib_list;
    if (!lib_list_json.is_array()) {
      return std::nullopt;
    }
    for (const auto& lib_entry : lib_list_json.array_range()) {
      if (!lib_entry.contains("name") || !lib_entry.contains("path") || !lib_entry.contains("sym")) {
        return std::nullopt;
      }
      LibInfo lib_info{ lib_entry["name"].as_string(), lib_entry["path"].as_string(), lib_entry["sym"].as_string() };

      if (lib_list.find(lib_info.name) != lib_list.end()) {
        // Duplicate entry found -> Do not process further
        return std::nullopt;
      }
      lib_list[lib_info.name] = lib_info;
    }
    return lib_list;
  }

  std::optional<AppConfig> jsonToAppConfig(const json& app_cfg_json)
  {
    AppConfig app_cfg;
    if (app_cfg_json.contains("agent_lib_list")) {
      auto lib_list = jsonToLibList(app_cfg_json["agent_lib_list"]);
      if(!lib_list.has_value()){
        return std::nullopt;
      }
      app_cfg.agent_lib_list = lib_list.value();
    }

    if (app_cfg_json.contains("transport_lib_list")) {
      auto lib_list = jsonToLibList(app_cfg_json["transport_lib_list"]);
      if(!lib_list.has_value()){
        return std::nullopt;
      }
      app_cfg.transport_lib_list = lib_list.value();
    }

    if (app_cfg_json.contains("path_to_extra_lib_list")) {
      std::string path_to_extra_lib_list = app_cfg_json["path_to_extra_lib_list"].as_string();
      app_cfg.path_to_extra_lib_list = std::filesystem::weakly_canonical(path_to_extra_lib_list).string();
    }

    if (app_cfg_json.contains("path_to_startup_user_plan")) {
      std::string path_to_startup_user_plan = app_cfg_json["path_to_startup_user_plan"].as_string();
      app_cfg.path_to_startup_user_plan = std::filesystem::weakly_canonical(path_to_startup_user_plan).string();
    }

    if (app_cfg_json.contains("apply_user_plan_on_startup")){
      app_cfg.apply_user_plan_on_startup = app_cfg_json["apply_user_plan_on_startup"].as_bool();
    }

    return app_cfg;
  }

  std::optional<UserPlan> jsonToUserPlan(const json& plan_json)
  {
    UserPlan plan_result;

    // Extracting policy
    if (plan_json.contains("policy")) {
      std::string user_plan_policy = plan_json["policy"].as_string();
      if (user_plan_policy == "discard") {
        plan_result.policy = UserPlanPolicy::DISCARD;
      } else if (user_plan_policy == "best_effort") {
        plan_result.policy = UserPlanPolicy::BEST_EFFORT;
      } else { // unknown policy, return nullopt
        return std::nullopt;
      }
    }

    // Extracting Endpoint List
    // If it does not contain endpoint_list, we assume endpoint_list is empty
    if (plan_json.contains("endpoint_list")) {
      auto endpoint_list = jsonToEndpointList(plan_json["endpoint_list"], plan_result.policy);
      if (!endpoint_list.has_value()) {
        if (plan_result.policy == UserPlanPolicy::DISCARD) {
          return std::nullopt;
        } else { // For best effort policy, we assume the list as an empty list.
          endpoint_list = std::unordered_map<std::string, MavlinkEndpointPlanEntry>();
        }
      }
      plan_result.endpoint_list = endpoint_list.value();
    }

    // Extracting Agent List
    // If it does not contain agent_list, we assume agent_list is empty
    if (plan_json.contains("agent_list")) {
      auto agent_list = jsonToAgentList(plan_json["agent_list"], plan_result.policy);
      if (!agent_list.has_value()) {
        if (plan_result.policy == UserPlanPolicy::DISCARD) {
          return std::nullopt;
        } else { // For best effort policy, we assume the list as an empty list.
          agent_list = std::unordered_map<std::string, AgentPlanEntry>();
        }
      }
      plan_result.agent_list = agent_list.value();
    }
    return plan_result;
  }

  std::string agentStateToString(const AgentState& state)
  {
    std::string result;
    switch (state) {
      case AgentState::ACTIVE: {
        result = "active";
        break;
      }

      case AgentState::IDLE: {
        result = "idle";
        break;
      }

      case AgentState::STARTING: {
        result = "starting";
        break;
      }

      case AgentState::STOPPING: {
        result = "stopping";
        break;
      }

      default: {
        result = "unknown agent state";
        break;
      }
    }
    return result;
  }

  std::string endpointStateToString(const MavlinkEndpointState& state)
  {
    std::string result;
    switch (state) {
      case MavlinkEndpointState::CONNECTED: {
        result = "connected";
        break;
      }

      case MavlinkEndpointState::CONNECTING: {
        result = "connecting";
        break;
      }

      case MavlinkEndpointState::DISCONNECTED: {
        result = "disconnected";
        break;
      }

      case MavlinkEndpointState::DISCONNECTING: {
        result = "disconnecting";
        break;
      }

      default: {
        result = "unknown endpoint state";
        break;
      }
    }
    return result;
  }

  //--------------------------------------------------------------------------------------------------------------------------------------------

  std::optional<LibList> fstreamToLibList(std::ifstream& json_fstream){
    json lib_list_json;
    try {
      lib_list_json = json::parse(json_fstream);
    } catch (const ser_error& e) {
      return std::nullopt;
    }

    return jsonToLibList(lib_list_json);
  }

  std::optional<AppConfig> fstreamToAppConfig(std::ifstream& json_fstream)
  {
    json app_config_json;
    try {
      app_config_json = json::parse(json_fstream);
    } catch (const ser_error& e) {
      return std::nullopt;
    }

    return jsonToAppConfig(app_config_json);
  }

  std::optional<UserPlan> fstreamToUserPlan(std::ifstream& json_fstream)
  {
    json plan_json;
    try {
      plan_json = json::parse(json_fstream);
    } catch (const ser_error& e) {
      return std::nullopt;
    }
    return jsonToUserPlan(plan_json);
  }

  std::optional<UserPlan> stringToUserPlan(const std::string& json_str)
  {
    json plan_json;
    try {
      plan_json = json::parse(json_str);
    } catch (const ser_error& e) {
      return std::nullopt;
    }
    return jsonToUserPlan(plan_json);
  }

  std::string executionResultListToJsonString(const ExecutionResultList& list)
  {
    json execution_result;

    execution_result["endpoint_plan_result"] = json{ json_array_arg };
    for (const auto& [name, result] : list.endpoint_plan_result) {
      json entry_result;
      entry_result["name"] = name;
      entry_result["success"] = result.success;
      entry_result["messages"] = json{ json_array_arg };
      for (const auto& msg : result.messages) {
        entry_result["messages"].push_back(msg);
      }
      execution_result["endpoint_plan_result"].push_back(entry_result);
    }

    execution_result["agent_plan_result"] = json{ json_array_arg };
    for (const auto& [name, result] : list.agent_plan_result) {
      json entry_result;
      entry_result["name"] = name;
      entry_result["success"] = result.success;
      entry_result["messages"] = json{ json_array_arg };
      for (const auto& msg : result.messages) {
        entry_result["messages"].push_back(msg);
      }
      execution_result["agent_plan_result"].push_back(entry_result);
    }

    return execution_result.as_string();
  }

  json vectorOfStringToJson(const std::vector<std::string>& list)
  {
    json j_vec{ json_array_arg };
    for (const auto& str : list) {
      j_vec.push_back(str);
    }
    return j_vec;
  }

  std::string agentListToJsonString(const std::vector<std::string>& list)
  {
    json j_agent_list;
    j_agent_list["agent_list"] = vectorOfStringToJson(list);
    return j_agent_list.as_string();
  }

  std::string endpointListToJsonString(const std::vector<std::string>& list)
  {
    json j_endpoint_list;
    j_endpoint_list["endpoint_list"] = vectorOfStringToJson(list);
    return j_endpoint_list.as_string();
  }

  std::string agentAndEndpointTypeListToJsonString(const AgentAndEndpointTypeList& list)
  {
    json j_res;
    j_res["agents"] = json{ json_array_arg };
    for (const auto& [name, type] : list.agent_type) {
      json j_entry;
      j_entry["name"] = name;
      j_entry["type"] = type;
      j_res["agents"].push_back(j_entry);
    }

    j_res["endpoints"] = json{ json_array_arg };
    for (const auto& [name, type] : list.endpoint_type) {
      json j_entry;
      j_entry["name"] = name;
      j_entry["type"] = type;
      j_res["endpoints"].push_back(j_entry);
    }
    return j_res.as_string();
  }

  std::optional<AgentAndEndpointTypeList> agentAndEndpointTypeListFromJsonString(const std::string& json_str)
  {
    json j;
    try {
      j = json::parse(json_str);
    } catch (...) {
      return std::nullopt;
    }
    if (!j.is_object() || !j.contains("agents") || !j["agents"].is_array() ||
        !j.contains("endpoints") || !j["endpoints"].is_array()) {
      return std::nullopt;
    }

    AgentAndEndpointTypeList result;
    for (const auto& entry : j["agents"].array_range()) {
      if (!entry.is_object() || !entry.contains("name") || !entry["name"].is_string() ||
          !entry.contains("type") || !entry["type"].is_string()) {
        return std::nullopt;
      }
      result.agent_type[entry["name"].as_string()] = entry["type"].as_string();
    }
    for (const auto& entry : j["endpoints"].array_range()) {
      if (!entry.is_object() || !entry.contains("name") || !entry["name"].is_string() ||
          !entry.contains("type") || !entry["type"].is_string()) {
        return std::nullopt;
      }
      result.endpoint_type[entry["name"].as_string()] = entry["type"].as_string();
    }
    return result;
  }

  std::string agentStatusToJsonString(const pendarlab::sdk::mavlink_hub::AgentState& state)
  {
    json j_res;
    j_res["agent_status"] = agentStateToString(state);
    return j_res.as_string();
  }

  std::string endpointStatusToJsonString(const pendarlab::lib::comm::MavlinkEndpointState& state)
  {
    json j_res;
    j_res["endpoint_status"] = endpointStateToString(state);
    return j_res.as_string();
  }

  std::string agentStatusListToJsonString(const std::unordered_map<std::string, pendarlab::sdk::mavlink_hub::AgentState>& list)
  {
    json j_res;
    j_res["agent_status_list"] = json{ json_array_arg };
    for (const auto& [name, status] : list) {
      json j_entry;
      j_entry["name"] = name;
      j_entry["status"] = status;
      j_res["agent_status_list"].push_back(j_entry);
    }
    return j_res.as_string();
  }

  std::string agentReportToJsonString(const std::string& name, const std::string& report)
  {
    json j_res;
    json j_entry;
    j_entry["name"] = name;
    j_entry["report"] = report;
    j_res["agent_report"] = j_entry;
    return j_res.as_string();
  }

  std::string agentReportListToJsonString(const std::unordered_map<std::string, std::string>& list)
  {
    json j_res;
    j_res["agent_report_list"] = json{ json_array_arg };
    for (const auto& [name, report] : list) {
      json j_entry;
      j_entry["name"] = name;
      j_entry["report"] = report;
      j_res["agent_report_list"].push_back(j_entry);
    }
    return j_res.as_string();
  }

  std::string endpointStatusListToJsonString(const std::unordered_map<std::string, pendarlab::lib::comm::MavlinkEndpointState>& list)
  {
    json j_res;
    j_res["endpoint_status_list"] = json{ json_array_arg };
    for (const auto& [name, status] : list) {
      json j_entry;
      j_entry["name"] = name;
      j_entry["status"] = status;
      j_res["endpoint_status_list"].push_back(j_entry);
    }
    return j_res.as_string();
  }

  std::optional<std::vector<std::pair<std::string, std::string>>> agentStatusListFromJsonString(const std::string& json_str)
  {
    json j;
    try {
      j = json::parse(json_str);
    } catch (...) {
      return std::nullopt;
    }
    if (!j.is_object() || !j.contains("agent_status_list") || !j["agent_status_list"].is_array()) {
      return std::nullopt;
    }

    std::vector<std::pair<std::string, std::string>> result;
    for (const auto& entry : j["agent_status_list"].array_range()) {
      // The list encoder serializes the raw AgentState enum value as an integer,
      // so decode it into the enum and reuse the single-status string mapping.
      if (!entry.is_object() || !entry.contains("name") || !entry["name"].is_string() ||
          !entry.contains("status") || !entry["status"].is_number()) {
        return std::nullopt;
      }
      auto state = static_cast<AgentState>(entry["status"].as<int>());
      result.emplace_back(entry["name"].as_string(), agentStateToString(state));
    }
    return result;
  }

  std::optional<std::vector<std::pair<std::string, std::string>>> agentReportListFromJsonString(const std::string& json_str)
  {
    json j;
    try {
      j = json::parse(json_str);
    } catch (...) {
      return std::nullopt;
    }
    if (!j.is_object() || !j.contains("agent_report_list") || !j["agent_report_list"].is_array()) {
      return std::nullopt;
    }

    std::vector<std::pair<std::string, std::string>> result;
    for (const auto& entry : j["agent_report_list"].array_range()) {
      // The list encoder serializes each {name, report} entry with the report
      // string transported as-is (no format imposed or transformed).
      if (!entry.is_object() || !entry.contains("name") || !entry["name"].is_string() ||
          !entry.contains("report") || !entry["report"].is_string()) {
        return std::nullopt;
      }
      result.emplace_back(entry["name"].as_string(), entry["report"].as_string());
    }
    return result;
  }

  std::optional<std::vector<std::pair<std::string, std::string>>> endpointStatusListFromJsonString(const std::string& json_str)
  {
    json j;
    try {
      j = json::parse(json_str);
    } catch (...) {
      return std::nullopt;
    }
    if (!j.is_object() || !j.contains("endpoint_status_list") || !j["endpoint_status_list"].is_array()) {
      return std::nullopt;
    }

    std::vector<std::pair<std::string, std::string>> result;
    for (const auto& entry : j["endpoint_status_list"].array_range()) {
      if (!entry.is_object() || !entry.contains("name") || !entry["name"].is_string() ||
          !entry.contains("status") || !entry["status"].is_number()) {
        return std::nullopt;
      }
      auto state = static_cast<MavlinkEndpointState>(entry["status"].as<int>());
      result.emplace_back(entry["name"].as_string(), endpointStateToString(state));
    }
    return result;
  }

} // namespace pendarlab::app::mavlink_hub::json_utils