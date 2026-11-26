# Command behavior specification

This document is the **intended** behavior reference for the eight commands that the `mavlink_hub` CLI menu exposes. It is the source of truth that the whole-system functional test ([`functional-test.md`](functional-test.md)) checks against, in particular scenario G.

The hub's CLI menu offers exactly these eight commands (in menu order):

| # | Command | Payload | Lists / targets |
|---|---------|---------|-----------------|
| 1 | `get_endpoint_list` | not required | all endpoints |
| 2 | `get_endpoint_status` | required (`{"name": ...}`) | one endpoint |
| 3 | `get_endpoint_status_all` | not required | all endpoints |
| 4 | `get_agent_list` | not required | all agents |
| 5 | `get_agent_status` | required (`{"name": ...}`) | one agent |
| 6 | `get_agent_status_all` | not required | all agents |
| 7 | `get_agent_report` | required (`{"name": ...}`) | one agent |
| 8 | `get_agent_report_all` | not required | all agents |

## List commands (no payload required)

`get_endpoint_list`, `get_agent_list`, `get_endpoint_status_all`, `get_agent_status_all`, `get_agent_report_all` do **not** require a payload. Executing one of these commands should populate the Command Result Pane with the full set of requested items and their data, **regardless of whether the command payload is empty or filled**:

- `get_endpoint_list` → lists **7** transports.
- `get_endpoint_status_all` → lists **7** transports, each with its status.
- `get_agent_list` → lists **8** agents.
- `get_agent_status_all` → lists **8** agents, each with its status.
- `get_agent_report_all` → lists **8** agents, each with its report.

## Single-item commands (payload required)

`get_endpoint_status`, `get_agent_status`, and `get_agent_report` take a payload that must be JSON of the form `{"name": "<value>"}`. Their behavior depends on the payload:

- **Empty payload** → the Command Result Pane shows an error indication with a message.
- **Non-JSON payload** (not valid JSON) → the Command Result Pane shows an error indication with a message.
- **JSON payload without a `name` key** (e.g. `{}` or `{"other": "x"}`) → the Command Result Pane shows an error indication with a message.
- **JSON payload `{"name": "<value>"}`**:
  - `<value>` is a registered item → the Command Result Pane shows the current status (for status commands) or report (for the report command) of that item.
  - `<value>` is **not** registered → the Command Result Pane shows an error indication with a message.

## Implementation Notes

> The intended behavior above is what scenario G verifies against. This section records how the current implementation actually behaves, so a discrepancy between the two surfaces as a test finding rather than an assumption.

> At the time of writing, `AppService::executeCommand` handles the single-item commands by treating the **entire command payload as a bare name** — it does not parse the payload as `{"name": ...}` JSON. For example, `get_endpoint_status` passes `cmd.payload` straight to `manager.getMavlinkEndpointState(...)`. Consequently:
> - An empty payload yields an "…name is missing" error and a non-registered name yields a "…name […] is not registered" error.
> - A JSON-shaped payload (e.g. the intended `{"name": "..."}`) is currently compared as the literal name string, so the `{"name": ...}` form would not behave as specified above and the more granular non-JSON / missing-key error cases are not currently distinguished.

