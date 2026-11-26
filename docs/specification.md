# mavlink_hub specification

This document is the **intended** specification of `mavlink_hub` as a whole
system. It is the source of truth that the whole-system functional test
([`functional-test.md`](functional-test.md)) verifies against: each test
scenario addresses one or more of the specifications below and records whether
the implementation matches them.

Each specification is identified by an `MH-<n>` id. The ids are assigned flat
and sequentially so they stay stable as further specifications are added later.

## Startup and configuration

### MH-1 — With or without a config
`mavlink_hub` can be run **with or without** a config file. Running without a
config still opens the CLI and shows an empty overview.

### MH-2 — Config contents
A config file for `mavlink_hub` should contain: the **transport libraries**, the
**agent libraries**, the **path to a user plan**, and **whether to apply the user
plan during app startup**.

### MH-3 — User plan keys
A user plan should contain the keys `"policy"`, `"endpoint_list"`, and
`"agent_list"`.

### MH-4 — Problematic config must not crash
Starting `mavlink_hub` with a **problematic config** (e.g. a nonexistent path or
an unparseable config file) should **not crash**; it should exit gracefully.

### MH-5 — Problematic user plan must not crash
Starting `mavlink_hub` with a config that leads to a **problematic user plan**
(e.g. the plan file does not exist, is not parseable, or is missing required
fields) should **not crash**; it should exit gracefully.

### MH-6 — Plan specified but not applied → empty overview
Starting `mavlink_hub` with a parseable config whose
`apply_user_plan_on_startup` is `false` results in an **empty overview pane**,
regardless of whether `agent_lib_list` / `transport_lib_list` are filled.

### MH-7 — Plan applied with empty lib lists → empty overview
Starting `mavlink_hub` with a parseable config whose
`apply_user_plan_on_startup` is `true` but with **empty lib lists** results in an
**empty overview pane**.

### MH-8 — Plan applied with proper lib lists → filled overview
Starting `mavlink_hub` with a parseable config whose
`apply_user_plan_on_startup` is `true` and with **proper (non-empty) lib lists**
results in an **overview pane that is filled per the plan**.

## Overview pane and UI

### MH-9 — Resizable overview columns
The column widths in the overview pane should be **resizable** by the operator.

### MH-10 — Tab cycles Command Lists / Payload / Command Action
Pressing `Tab` should cycle focus between **Command Lists**, **Payload**, and
**Command Action**.

### MH-11 — CLI UI structure
The CLI should render a **Title**, a **Command Pane**, a **Command Result Pane**,
an **Overview Pane**, and an **Application Status** bar. For the exact parts and
their layout, see [`unicode-cli-layout.md`](unicode-cli-layout.md) (Title Bar,
Command Lists Pane, Payload Pane, Command Info, Action Pane, Command Result
Pane, Agent List Table, Endpoint List Table, Application Status Bar).

### MH-12 — Periodic report refresh
The agent report shown in the overview should **refresh periodically** at the
configured report refresh period, so the displayed report values update over
time.

### MH-13 — Adjustable report refresh period
The report refresh period is adjustable through the `-` / `+` control (see
[`unicode-cli-layout.md`](unicode-cli-layout.md), Report Refresh Period
Control), stepping within the supported bounds.

## Commands

The CLI menu offers exactly eight user commands. Each is specified below with
its payload requirements and expected results. The exact lists (e.g. how many
endpoints or agents exist) come from the executing scenario; a command should
report **all** currently-registered items of its subject.

### MH-14 — `get_endpoint_list`
Does **not** require a command payload. Executing it should **list all
currently-registered endpoints** in the Command Result Pane, regardless of
whether the command payload is empty or filled.

### MH-15 — `get_endpoint_status`
Requires a payload. Expected behavior:
- With an **empty payload**, the Command Result Pane shows an error indication
  with a message.
- With a **non-JSON payload**, the Command Result Pane shows an error indication
  with a message.
- With a **JSON payload**:
  - `{"name": "<value>"}`:
    - `<value>` exists → the current status of endpoint `<value>` is shown.
    - `<value>` does not exist → the Command Result Pane shows an error
      indication with a message.
  - The `"name"` key does not exist → the Command Result Pane shows an error
    indication with a message.

### MH-16 — `get_endpoint_status_all`
Does **not** require a command payload. Executing it should **list all
endpoints, each with its status**, in the Command Result Pane, regardless of
whether the command payload is empty or filled.

### MH-17 — `get_agent_list`
Does **not** require a command payload. Executing it should **list all
currently-registered agents** in the Command Result Pane, regardless of whether
the command payload is empty or filled.

### MH-18 — `get_agent_status`
Requires a payload. Expected behavior:
- With an **empty payload**, the Command Result Pane shows an error indication
  with a message.
- With a **non-JSON payload**, the Command Result Pane shows an error indication
  with a message.
- With a **JSON payload**:
  - `{"name": "<value>"}`:
    - `<value>` exists → the current status of agent `<value>` is shown.
    - `<value>` does not exist → the Command Result Pane shows an error
      indication with a message.
  - The `"name"` key does not exist → the Command Result Pane shows an error
    indication with a message.

### MH-19 — `get_agent_status_all`
Does **not** require a command payload. Executing it should **list all agents,
each with its status**, in the Command Result Pane, regardless of whether the
command payload is empty or filled.

### MH-20 — `get_agent_report`
Requires a payload. Expected behavior:
- With an **empty payload**, the Command Result Pane shows an error indication
  with a message.
- With a **non-JSON payload**, the Command Result Pane shows an error indication
  with a message.
- With a **JSON payload**:
  - `{"name": "<value>"}`:
    - `<value>` exists → the current report of agent `<value>` is shown.
    - `<value>` does not exist → the Command Result Pane shows an error
      indication with a message.
  - The `"name"` key does not exist → the Command Result Pane shows an error
    indication with a message.

### MH-21 — `get_agent_report_all`
Does **not** require a command payload. Executing it should **list all agents,
each with its report**, in the Command Result Pane, regardless of whether the
command payload is empty or filled.

## Implementation Notes

> The specifications above state the **intended** behavior. This section records
> how the current implementation actually behaves, so a discrepancy between the
> two surfaces as a test finding rather than an assumption.
>
> At the time of writing, `AppService::executeCommand` handles the single-item
> commands (MH-15, MH-18, MH-20) by treating the **entire command payload as a
> bare name** — it does not parse the payload as `{"name": ...}` JSON. For
> example, `get_endpoint_status` passes `cmd.payload` straight to
> `manager.getMavlinkEndpointState(...)`. Consequently:
> - An empty payload yields an "…name is missing" error and a non-registered
>   name yields a "…name […] is not registered" error.
> - A JSON-shaped payload (e.g. the intended `{"name": "..."}`) is currently
>   compared as the literal name string, so the `{"name": ...}` form would not
>   behave as specified above and the more granular non-JSON / missing-key error
>   cases are not currently distinguished.
>
> This is a **check task** — it does not change this behavior. Any mismatch found
> by running a scenario against this document is recorded as a finding for later
> work.
