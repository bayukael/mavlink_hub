# Functional test — whole-system check of `mavlink_hub`

This document is the reproducible functional-test procedure for `mavlink_hub` as a whole system. It runs the hub as a real application (the `mavlink_hub` binary with its CLI UI) through a set of config / startup scenarios and CLI/UI behavior checks, and records what was observed. It is a *verification* procedure, not an automated unit test: the run results are reported in the workspace task that ran it, not in this repository (results go stale; this doc stays stable).

The procedure is driven by the helper script [`test/functional-test/run_scenario.sh`](../test/functional-test/run_scenario.sh) and its per-scenario config fixtures in [`test/functional-test/fixtures/`](../test/functional-test/fixtures/). The script only handles* launching the hub with the right config for each scenario; the operator observes the TUI and records the outcome.

The *intended* behavior of `mavlink_hub`, including the eight CLI commands and the UI/overview behavior, is specified in [`docs/specification.md`](specification.md), where each specification is identified by an `MH-<n>` id. Each scenario below states which `MH-<n>` specifications it addresses; a scenario records whether the specification is implemented (pass) or not (finding).

> **Automatable vs. human-observed:** each check below is tagged either `[automatable]` (its outcome is deterministic and checkable in a headless / CI run at some later point) or `[human-observed]` (it requires a person to look at the rendered TUI). The "no crash" property is the config-level automatable core; everything about the screen contents and the live UI is human-observed.

## Scope

This test exercises the [minimal hub bundle](README.md#quick-start-build): the `mavlink_hub` application built against `mavlink_hub_sdk`, `mavlink_endpoint`, and `byte_transport`, driven with the in-repo mock plugins (`MavlinkHubMockAgent`, `MavlinkHubMockByteTransport`). No external plugins or a real simulator are used, so the whole test is self-contained in this repository.

The scenarios are:

| Id | Setup | Spec | Expected |
|----|-------|------|----------|
| A  | no config | MH-4, MH-14 | TUI opens, empty overview; CLI/UI structure |
| B  | nonexistent config path | MH-7 | exits cleanly (code 1), no TUI |
| C  | unparseable JSON config | MH-7 | exits cleanly (code 1), no TUI |
| D  | config: user plan specified, `apply_user_plan_on_startup:false` | MH-9 | TUI opens, empty overview |
| E  | config: user plan applied, empty lib lists | MH-10 | TUI opens, empty overview |
| F  | config: user plan applied, filled lib lists | MH-11, MH-15 | TUI opens, overview filled per plan |
| G  | config: user plan applied, 8 agents + 7 transports | MH-11, MH-12, MH-13, MH-17…MH-24 | TUI opens, filled overview; overview + command behavior per [`specification.md`](specification.md) |
| H  | config: plan path does not exist | MH-8 | no crash |
| I  | config: plan file unparseable | MH-8 | no crash |
| J  | config: plan file missing required fields | MH-8 | no crash |

## Prerequisites

- **Build** the hub and the mock plugins into a build tree (this doc assumes the default `build/`; pass `--build-dir` to the runner if you use another):

  ```bash
  cmake -S . -B build -DCMAKE_PREFIX_PATH=<abs-path-to-pendarlab-packages> -DMAVLINK_HEADER_DIR=<abs-path-to-mavlink-headers>
  cmake --build build
  ```

  This produces `build/mavlink_hub`, `build/libMavlinkHubMockAgent.so`, and `build/libMavlinkHubMockByteTransport.so`.

  > **Important — use an absolute `CMAKE_PREFIX_PATH`.** CMake resolves a *relative* prefix path against the build directory, not your current directory, so `-DCMAKE_PREFIX_PATH=./mhp_set_deps_install` fails to find the installed `PendarlabMavlinkHubSdk` package even though the Config file exists. Use the absolute path to the install prefix.

- A **real terminal** for the TUI scenarios (A, D, E, F, G, H, I, J). The `mavlink_hub` CLI is a full-screen FTXUI application; you must run it in a terminal you can see and interact with. Quit with `Ctrl-C` (the app traps SIGINT/SIGTERM and shuts down cleanly).

## Running a scenario

From the repository root:

```bash
test/functional-test/run_scenario.sh <A|B|C|D|E|F|G|H|I|J> [--build-dir <dir>]
```

The script launches `mavlink_hub` with the correct config for that scenario and hands control to the TUI. Scenarios B and C exit immediately (see below); the rest keep the TUI open for you to inspect, then you quit with `Ctrl-C`.

Each scenario is logged below with its setup, expected behavior, and how to observe it. Run them in order.

## Config-level scenarios (A–J)

The shared property across all scenarios is **no crash**: the process must either stay alive and render the TUI, or (for B/C) terminate with a clean exit code rather than crashing (segfault, abort, uncaught exception). This shared property is [automatable]: it can be decided without looking at the screen (stays-alive vs. clean-exit-code). The subsequent *content* checks are [human-observed].

### Scenario A — no config (and CLI/UI structure)

- **Spec:** MH-4, MH-14.
- **Setup:** `test/functional-test/run_scenario.sh A`. No config file is passed.
- **Expected:** the TUI opens with `Application Status: Running`; the Overview Pane shows the Agent List and Endpoint List, both empty (each renders an `(empty)` row). The CLI/UI structure checks below are verified in this state.
- **Observe [automatable]:** the process stays alive and the TUI renders.
- **Observe [human-observed] — overview:** the overview pane is empty.
- **Observe [human-observed] — UI structure (MH-14):**
  - A **Title** bar at the top (`Mavlink Hub UI`).
  - A **Command Pane** showing the command list, a Payload input, and an Action area (`[Execute Command]`, `[Clear Payload]`, `[Clear Result]`).
  - A **Command Result Pane** titled `Command Result` (empty until a command runs).
  - An **Overview Pane** with the Agent List and Endpoint List.
  - An **Application Status** bottom bar (`Application Status: Running`).
- **Observe [human-observed] — command execution:** select an in-menu command (e.g. `get_endpoint_list`) and execute it; confirm its result appears in the Command Result Pane. Under scenario A the lists are empty, so the result reflects an empty list — the point is that a result is rendered.

### Scenario B — nonexistent config path
- **Spec:** MH-7.
- **Setup:** `test/functional-test/run_scenario.sh B`. The hub is launched with `-c <build-dir>/no_such_config_file.json` (a path that does not exist).
- **Expected:** the app *does not* open the TUI; it exits immediately with **code 1**. The startup arg parser reports a fatal error when the config path cannot be canonicalized. This exit is a clean and non-crashing exit. But one should note that it **terminates** rather than staying in the CLI.
- **Observe [automatable]:** exit code is 1 and no TUI was shown.

### Scenario C — unparseable JSON config
- **Spec:** MH-7.
- **Setup:** `test/functional-test/run_scenario.sh C`. The hub is launched with the broken-JSON fixture `fixtures/scenario_c_unparseable_config/unparseable_app_config.json`.
- **Expected:** the app *does not* open the TUI; it exits immediately with **code 1** (config JSON fails to parse). This exit is a clean and non-crashing exit. But one should note that it **terminates** rather than staying in the CLI.
- **Observe [automatable]:** exit code is 1 and no TUI was shown.

### Scenario D — plan specified, not applied
- **Spec:** MH-9.
- **Setup:** `test/functional-test/run_scenario.sh D`. Uses `fixtures/scenario_d_plan_not_applied/app_config.json`: it fills `agent_lib_list` and `transport_lib_list`, sets `path_to_startup_user_plan`, and sets `apply_user_plan_on_startup:false`.
- **Expected:** the TUI opens and stays running; the plan is loaded but *not* applied, so the Overview Pane is **empty** regardless of the populated lib lists.
- **Observe [automatable]:** no crash — TUI stays running.
- **Observe [human-observed]:** overview pane is empty.

### Scenario E — plan applied, empty lib lists
- **Spec:** MH-10.
- **Setup:** `test/functional-test/run_scenario.sh E`. Uses `fixtures/scenario_e_plan_applied_empty_libs/app_config.json`: `apply_user_plan_on_startup:true` with `path_to_startup_user_plan` set, but both lib lists **empty**.
- **Expected:** the TUI opens and stays running; because no agent/transport library is registered, nothing in the plan can be created, so the Overview Pane is **empty**.
- **Observe [automatable]:** no crash — TUI stays running.
- **Observe [human-observed]:** overview pane is empty.

### Scenario F — plan applied, filled lib lists
- **Spec:** MH-11, MH-15.
- **Setup:** `test/functional-test/run_scenario.sh F`. Uses `fixtures/scenario_f_plan_applied/app_config.json`: `apply_user_plan_on_startup:true` with both lib lists filled and `path_to_startup_user_plan` pointing at `fixtures/user_plan.json`.
- **Expected:** the TUI opens and stays running; the plan is applied, so the Overview Pane is **filled** with one endpoint (`pixhawk_serial` connected) and one agent (`gz_bridge_iris` active), and the Agent List **Report** column shows the agent's report value.
- **Observe [automatable]:** no crash — TUI stays running.
- **Observe [human-observed]:** the overview is filled per the plan; the agent entry shows an `active` status and a report; the endpoint entry shows a connected status. Note the TUI truncates long names to the rendered column width (e.g. `gz_bridge_iris` may render as `gz_bridge_ir`), so judge by the single populated row, not the exact full string.
- **Observe [human-observed] — periodic report refresh (MH-15):** watch the agent **Report** column for several seconds — the mock agent's report value cycles (e.g. `MockAgent Report: 1`, then `2`, `3`, …), confirming the overview refreshes at the configured report period.

### Scenario G — plan applied, 8 agents + 7 transports (command & overview behavior)

- **Spec:** MH-11, MH-12, MH-13, MH-17…MH-24.
- **Setup:** `test/functional-test/run_scenario.sh G`. Uses `fixtures/scenario_g_plan_applied/app_config.json`: `apply_user_plan_on_startup:true` with both lib lists filled, and `path_to_startup_user_plan` pointing at `fixtures/user_plan_g.json`. That plan declares **8 agents** and **7 transports** (all `mock_agent` / `mock_byte_transport`) in this state pattern:

  - Agents: `agent_1` idle, `agent_2..3` started, `agent_4..6` idle, `agent_7..8` started (i.e. started: 2, 3, 7, 8; idle: 1, 4, 5, 6).
  - Transports: `transport_1` disconnected, `transport_2..3` connected, `transport_4..6` disconnected, `transport_7` connected (i.e. connected: 2, 3, 7; disconnected: 1, 4, 5, 6).

- **Expected:** the TUI opens and stays running; the Overview Pane is **filled** with the 8 agents (started ones `active`, idle ones `idle`) and the 7 transports (connected vs. disconnected). Command behavior is verified against [`docs/specification.md`](specification.md).
- **Observe [automatable]:** no crash — TUI stays running.
- **Observe [human-observed] — overview:** the Agent List shows 8 agents with their status and report; the Endpoint List shows 7 transports with their status. Confirm the started/idle and connected/disconnected split matches the plan above.
- **Observe [human-observed] — resizable columns (MH-12):** drag (or otherwise resize) the column separators in the overview panes and confirm the columns resize.
- **Observe [human-observed] — tab navigation (MH-13):** press `Tab` and confirm focus cycles through **Command Lists → Payload → Command Action** (and back).
- **Observe [human-observed] — commands:** exercise each of the eight menu commands and check the Command Result Pane against the intended behavior in [`docs/specification.md`](specification.md):
  - `get_endpoint_list` → lists **7** transports (no payload needed) (MH-17).
  - `get_endpoint_status` → payload cases: empty, non-JSON, `{"name": ...}` (registered → status; not registered → error), missing `name` key → error (MH-18).
  - `get_endpoint_status_all` → lists **7** transports with statuses (MH-19).
  - `get_agent_list` → lists **8** agents (no payload needed) (MH-20).
  - `get_agent_status` → payload cases as above (MH-21).
  - `get_agent_status_all` → lists **8** agents with statuses (MH-22).
  - `get_agent_report` → payload cases as above (MH-23).
  - `get_agent_report_all` → lists **8** agents with reports (MH-24).

  Any difference from the specification (e.g. a discrepancy inherent to the current implementation) is recorded as a finding; see the **Implementation Notes** in the specification document.

### Scenarios H, I, J — problem with the user plan supplied in the config

- **Spec (all three):** MH-8 — if a **problematic user plan is passed in the config** (via `path_to_startup_user_plan`), starting `mavlink_hub` should **not crash**; it should exit gracefully.
- **Shared setup:** each scenario uses a *valid* config (filled lib lists, `apply_user_plan_on_startup:true`) whose `path_to_startup_user_plan` points at a **problematic** plan. Only *how* the plan is problematic differs.
- **Expected per MH-8 [automatable]:** the app does **not crash** and exits gracefully.
- **Actual observed:** the app does **not crash** (good), but it does **not exit gracefully** — it stays alive, opens the TUI, and shows an **empty overview**. No plan-failure/error message is surfaced to the operator. This divergence from the "exit gracefully" wording of MH-8 is recorded as a finding, not changed.
- **Observe [human-observed] — error surfacing:** check whether any error/indication about the failed plan is shown (e.g. in the TUI or application status). Currently none is surfaced.

### Scenario H — plan path does not exist
- **Spec:** MH-8.
- **Setup:** `test/functional-test/run_scenario.sh H`. Uses `fixtures/scenario_h_missing_plan/app_config.json`, whose `path_to_startup_user_plan` points at a file that does not exist.
- **Expected per MH-8 [automatable]:** no crash and graceful exit.
- **Observed:** no crash; app stays alive in the TUI with an empty overview (see the H/I/J note above).

### Scenario I — plan file is unparseable
- **Spec:** MH-8.
- **Setup:** `test/functional-test/run_scenario.sh I`. Uses `fixtures/scenario_i_unparseable_plan/app_config.json`, whose plan file (`unparseable_plan.json`) is not valid JSON.
- **Expected per MH-8 [automatable]:** no crash and graceful exit.
- **Observed:** no crash; app stays alive in the TUI with an empty overview (see the H/I/J note above).

### Scenario J — plan file missing required fields
- **Spec:** MH-8.
- **Setup:** `test/functional-test/run_scenario.sh J`. Uses `fixtures/scenario_j_incomplete_plan/app_config.json`, whose plan file (`incomplete_plan.json`) is valid JSON but is **missing required fields** (`endpoint_list`, `agent_list`).
- **Expected per MH-8 [automatable]:** no crash and graceful exit.
- **Observed:** no crash; app stays alive in the TUI with an empty overview (see the H/I/J note above).

