# mavlink_hub specification

This document is the **intended** specification of `mavlink_hub` as a whole system. It is the source of truth that the whole-system functional test ([`functional-test.md`](functional-test.md)) verifies against: each test scenario addresses one or more of the specifications below and records whether the implementation matches them.

Each specification is identified by an `MH-<n>` id. The ids are assigned flat and sequentially so they stay stable as further specifications are added later.

## Purpose and architecture

These specifications capture what `mavlink_hub` is and its core responsibilities (see [`../README.md`](../README.md) and [`ARCHITECTURE.md`](ARCHITECTURE.md) for the surrounding design).

### MH-1 — Endpoints that interact with MAVLink-speaking systems
`mavlink_hub` should be able to have **endpoints that interact with MAVLink-speaking systems** (e.g. autopilots, ground control stations) directly.

### MH-2 — Pluggable agents
`mavlink_hub` should be able to have **agents that are pluggable** — loaded at runtime — and that translate between the MAVLink world and a foreign system's protocol (e.g. simulators, onboard compute, middleware).

### MH-3 — Provide endpoint access to agents
`mavlink_hub` should be able to **provide endpoint access to agents**, so an agent can send and receive MAVLink messages via an endpoint.

## Startup and configuration

### MH-4 — With or without a config
`mavlink_hub` can be run **with or without** a config file. Running without a config still opens the CLI and shows an empty overview.

### MH-5 — Config contents
A config file for `mavlink_hub` should contain: the **transport libraries**, the **agent libraries**, the **path to a user plan**, and **whether to apply the user plan during app startup**.

### MH-6 — User plan keys
A user plan should contain the keys `"policy"`, `"endpoint_list"`, and `"agent_list"`.

### MH-7 — Problematic config must not crash
Starting `mavlink_hub` with a **problematic config** (e.g. a nonexistent path or an unparseable config file) should **not crash**; it should exit gracefully.

### MH-8 — Problematic user plan in the config must not crash
Starting `mavlink_hub` with a config that leads to a **problematic user plan** (e.g. the plan file does not exist, is not parseable, or is missing required fields) should **not crash**; it should exit gracefully.

### MH-9 — Plan specified but not applied → empty overview
Starting `mavlink_hub` with a parseable config whose `apply_user_plan_on_startup` is `false` results in an **empty overview pane**, regardless of whether `agent_lib_list` / `transport_lib_list` are filled.

### MH-10 — Plan applied with empty lib lists → empty overview
Starting `mavlink_hub` with a parseable config whose `apply_user_plan_on_startup` is `true` but with **empty lib lists** results in an **empty overview pane**.

### MH-11 — Plan applied with proper lib lists → filled overview
Starting `mavlink_hub` with a parseable config whose `apply_user_plan_on_startup` is `true` and with **proper (non-empty) lib lists** results in an **overview pane that is filled per the plan**.

## Overview pane and UI

### MH-12 — Resizable overview columns
The column widths in the overview pane should be **resizable** by the operator.

### MH-13 — Tab cycles Command Lists / Payload / Command Action
Pressing `Tab` should cycle focus between **Command Lists**, **Payload**, and **Command Action**.

### MH-14 — CLI UI structure
The CLI should render a **Title**, a **Command Pane**, a **Command Result Pane**, an **Overview Pane**, and an **Application Status** bar. For the exact parts and their layout, see [`unicode-cli-layout.md`](unicode-cli-layout.md) (Title Bar, Command Lists Pane, Payload Pane, Command Info, Action Pane, Command Result Pane, Agent List Table, Endpoint List Table, Application Status Bar).

### MH-15 — Periodic report refresh
The agent report shown in the overview should **refresh periodically** at the configured report refresh period, so the displayed report values update over time.

### MH-16 — Adjustable report refresh period
The report refresh period is adjustable through the `-` / `+` control (see [`unicode-cli-layout.md`](unicode-cli-layout.md), Report Refresh Period Control), stepping within the supported bounds.

## Commands

The CLI menu offers exactly eight user commands. Each is specified below with its payload requirements and expected results. The exact lists (e.g. how many endpoints or agents exist) come from the executing scenario; a command should report **all** currently-registered items of its subject.

### MH-17 — `get_endpoint_list`
Does **not** require a command payload. Executing it should **list all currently-registered endpoints** in the Command Result Pane, regardless of whether the command payload is empty or filled.

### MH-18 — `get_endpoint_status`
Requires a payload. Expected behavior:
- With an **empty payload**, the Command Result Pane shows an error indication with a message.
- With a **non-JSON payload**, the Command Result Pane shows an error indication with a message.
- With a **JSON payload**:
  - `{"name": "<value>"}`:
    - `<value>` exists → the current status of endpoint `<value>` is shown.
    - `<value>` does not exist → the Command Result Pane shows an error indication with a message.
  - The `"name"` key does not exist → the Command Result Pane shows an error indication with a message.

### MH-19 — `get_endpoint_status_all`
Does **not** require a command payload. Executing it should **list all endpoints, each with its status**, in the Command Result Pane, regardless of whether the command payload is empty or filled.

### MH-20 — `get_agent_list`
Does **not** require a command payload. Executing it should **list all currently-registered agents** in the Command Result Pane, regardless of whether the command payload is empty or filled.

### MH-21 — `get_agent_status`
Requires a payload. Expected behavior:
- With an **empty payload**, the Command Result Pane shows an error indication with a message.
- With a **non-JSON payload**, the Command Result Pane shows an error indication with a message.
- With a **JSON payload**:
  - `{"name": "<value>"}`:
    - `<value>` exists → the current status of agent `<value>` is shown.
    - `<value>` does not exist → the Command Result Pane shows an error indication with a message.
  - The `"name"` key does not exist → the Command Result Pane shows an error indication with a message.

### MH-22 — `get_agent_status_all`
Does **not** require a command payload. Executing it should **list all agents, each with its status**, in the Command Result Pane, regardless of whether the command payload is empty or filled.

### MH-23 — `get_agent_report`
Requires a payload. Expected behavior:
- With an **empty payload**, the Command Result Pane shows an error indication with a message.
- With a **non-JSON payload**, the Command Result Pane shows an error indication with a message.
- With a **JSON payload**:
  - `{"name": "<value>"}`:
    - `<value>` exists → the current report of agent `<value>` is shown.
    - `<value>` does not exist → the Command Result Pane shows an error indication with a message.
  - The `"name"` key does not exist → the Command Result Pane shows an error indication with a message.

### MH-24 — `get_agent_report_all`
Does **not** require a command payload. Executing it should **list all agents, each with its report**, in the Command Result Pane, regardless of whether the command payload is empty or filled.

## Implementation Notes

> The specifications above state the **intended** behavior. This section records how the current implementation actually behaves, so a discrepancy between the two surfaces as a test finding rather than an assumption.
>
> At the time of writing, `AppService::executeCommand` handles the single-item commands (MH-18, MH-21, MH-23) by treating the **entire command payload as a bare name** — it does not parse the payload as `{"name": ...}` JSON. For example, `get_endpoint_status` passes `cmd.payload` straight to `manager.getMavlinkEndpointState(...)`. Consequently:
> - An empty payload yields an "…name is missing" error and a non-registered name yields a "…name […] is not registered" error.
> - A JSON-shaped payload (e.g. the intended `{"name": "..."}`) is currently compared as the literal name string, so the `{"name": ...}` form would not behave as specified above and the more granular non-JSON / missing-key error cases are not currently distinguished.
