#pragma once

#include "app/app_service/IAppService.h"
#include "app/types/CommandResult.h"
#include "app/app_service/AppServiceCommand.h"

#include <chrono>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace pendarlab::app::mavlink_hub::test
{
  class MockAppService : public IAppService
  {
  public:
    CommandResult executeCommand(const AppServiceCommand& cmd) override;

    std::vector<AppServiceCommand> commands;
    bool fail_load_plan = false;
    bool fail_apply_plan = false;

    // Status data surfaced for the startup overview population fetch. Keyed by
    // entity name; the value is the raw AgentState / MavlinkEndpointState enum
    // integer, matching what the real AppService/JsonUtils status-list encoders
    // produce. Empty by default so unrelated tests see an empty overview.
    std::unordered_map<std::string, int> agent_status_all;
    std::unordered_map<std::string, int> endpoint_status_all;

    // Report data surfaced for the GET_AGENT_REPORT_ALL fetch (map: agent name
    // -> opaque report string), matching what the real AppService/JsonUtils
    // agent_report_list encoder produces. Empty by default.
    std::unordered_map<std::string, std::string> agent_report_all;

    // Type data surfaced for the GET_AGENTS_AND_ENDPOINTS_TYPE_ALL fetch (maps:
    // entity name -> type), matching what the real AppService/JsonUtils
    // agents/endpoints type-list encoder produces. Empty by default.
    std::unordered_map<std::string, std::string> agent_type_all;
    std::unordered_map<std::string, std::string> endpoint_type_all;

    // Optional: make a specific command sleep before returning, to give a
    // window for testing async / ignored-execute behavior. Default (no
    // slow_command, or zero delay) leaves existing behavior unchanged.
    std::optional<AppServiceCommandType> slow_command;
    std::chrono::milliseconds slow_delay{};

  private:
    static std::string encodeStatusList(const char* key, const std::unordered_map<std::string, int>& statuses);
    static std::string encodeTypeLists(const std::unordered_map<std::string, std::string>& agent_types,
                                       const std::unordered_map<std::string, std::string>& endpoint_types);
  };

  inline std::string MockAppService::encodeStatusList(const char* key, const std::unordered_map<std::string, int>& statuses)
  {
    std::string out = std::string("{ \"") + key + "\": [";
    bool first = true;
    for (const auto& [name, status] : statuses) {
      if (!first) {
        out += ", ";
      }
      first = false;
      out += "{ \"name\": \"" + name + "\", \"status\": " + std::to_string(status) + " }";
    }
    out += " ] }";
    return out;
  }

  inline std::string MockAppService::encodeTypeLists(const std::unordered_map<std::string, std::string>& agent_types,
                                                     const std::unordered_map<std::string, std::string>& endpoint_types)
  {
    auto encode = [](const std::unordered_map<std::string, std::string>& types) {
      std::string out = "[";
      bool first = true;
      for (const auto& [name, type] : types) {
        if (!first) {
          out += ", ";
        }
        first = false;
        out += "{ \"name\": \"" + name + "\", \"type\": \"" + type + "\" }";
      }
      out += "]";
      return out;
    };
    return "{ \"agents\": " + encode(agent_types) + ", \"endpoints\": " + encode(endpoint_types) + " }";
  }

  inline CommandResult MockAppService::executeCommand(const AppServiceCommand& cmd)
  {
    commands.push_back(cmd);

    if (slow_command.has_value() && cmd.cmd_type == *slow_command && slow_delay.count() > 0) {
      std::this_thread::sleep_for(slow_delay);
    }

    CommandResult result;
    result.success = true;
    switch (cmd.cmd_type) {
      case AppServiceCommandType::LOAD_PLAN_FROM_PATH: result.success = !fail_load_plan; break;
      case AppServiceCommandType::APPLY_CURRENT_PLAN: result.success = !fail_apply_plan; break;
      case AppServiceCommandType::GET_AGENT_STATUS_ALL:
        result.data = encodeStatusList("agent_status_list", agent_status_all);
        break;
      case AppServiceCommandType::GET_ENDPOINT_STATUS_ALL:
        result.data = encodeStatusList("endpoint_status_list", endpoint_status_all);
        break;
      case AppServiceCommandType::GET_AGENT_REPORT_ALL: {
        std::string out = "{ \"agent_report_list\": [";
        bool first = true;
        for (const auto& [name, report] : agent_report_all) {
          if (!first) {
            out += ", ";
          }
          first = false;
          out += "{ \"name\": \"" + name + "\", \"report\": \"" + report + "\" }";
        }
        out += " ] }";
        result.data = out;
        break;
      }
      case AppServiceCommandType::GET_AGENTS_AND_ENDPOINTS_TYPE_ALL:
        result.data = encodeTypeLists(agent_type_all, endpoint_type_all);
        break;
      default: break;
    }
    result.message.push_back(result.success ? "[MockAppService]: ok" : "[MockAppService]: failed");
    return result;
  }
} // namespace pendarlab::app::mavlink_hub::test
