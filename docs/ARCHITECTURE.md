# mavlink_hub Architecture

This document describes the architecture of **mavlink_hub** (Pendarlab), a C++17 application
that acts as a hub for communicating with multiple MAVLink endpoints through a set of runtime
loaded *agents*.

All application code lives in the `pendarlab::app::mavlink_hub` namespace and is built as
SHARED libraries (`pendarlab-mavlink_hub_*`). The project is composed of three cooperating
external packages:

- `pendarlab::MavlinkHubSdk` (`mavlink_hub_sdk`) — defines the `Agent`, `AgentDefinition`,
  `AgentState`, `IMavlinkEndpointUser`, and `IManagerResourceRequester` interfaces the hub
  programs against.
- `pendarlab::MavlinkEndpoint` (`mavlink_endpoint`) — the MAVLink endpoint abstraction
  (`MavlinkEndpoint`, `MavlinkEndpointState`/`Packet`/`Token`).
- `pendarlab::ByteTransport` (`byte_transport`) — pluggable transports with their own
  `Registry`/`TransportDefinition` access-control model.

The document follows the **C4 model**, zooming in from a system-context view of how the hub
sits among the systems around it, to the components inside the `mavlink_hub` container, and
finally to the class-level internals of each component.

---

## Level 1 — System Context

At the outermost level, `mavlink_hub` is one system among many. An **operator** drives the hub
through its user interface. The hub in turn talks to two broad families of external systems:

- **MAVLink-speaking systems** — anything that already speaks the MAVLink wire protocol. The
  hub connects to these directly through `MavlinkEndpoint` instances, which sit on top of a
  pluggable `byte_transport` (serial, UDP, TCP, ...).
- **Non-MAVLink-speaking systems** — anything that does not natively speak MAVLink. The hub
  reaches these through runtime-loaded **agents** that translate between MAVLink and the
  foreign system's own protocol/interface.

```mermaid
flowchart TB
  User["Operator / User<br/>(drives the hub via its UI)"]

  Hub["Mavlink Hub"]
  MavlinkSys["MAVLink-speaking System"]
  NonMavlinkSys["Non-MAVLink-speaking System"]

  Hub <-->|"MAVLink over byte_transport"| MavlinkSys
  User -->|"operates"| Hub
  Hub <-->|"translated by agents"| NonMavlinkSys
```

**Examples of MAVLink-speaking systems** — anything that already speaks the MAVLink wire
protocol, connected directly through `MavlinkEndpoint` instances sitting on a pluggable
`byte_transport` (serial, UDP, TCP, ...):

- **Autopilots** — PX4, ArduPilot.
- **Ground control stations** — QGroundControl, Mission Planner, MAVProxy (and other
  MAVLink GCS / companion tools).

**Examples of non-MAVLink-speaking systems** — anything that does not natively speak MAVLink,
reached through runtime-loaded **agents** that translate between MAVLink and the foreign
system's own protocol/interface:

- **Simulators** — Gazebo / Ignition, Isaac Sim.
- **Onboard compute** — a mission computer.
- **Middleware / tooling** — a ROS / ROS 2 bridge.
- **Custom hardware** — proprietary sensors or devices.

**Key idea:** the hub itself is MAVLink-centric — every endpoint it owns is a MAVLink
endpoint. A system that does not speak MAVLink is only reachable because an *agent* bridges
the hub's MAVLink world and the foreign system's world. This keeps the hub's core simple while
making integration points (the agents and endpoints) pluggable.

---

## Level 2 — Components

`mavlink_hub` is a single deployable, and therefore a single **container**. Zooming in, it is
made up of several cooperating **components**. The in-hub components (developed in this
codebase) live inside the container: **UI**, **Application**, and **Manager**. Alongside them,
the hub integrates two **external-sourced packages** — **Agents** and **Mavlink Endpoints** —
which are not developed here but whose instances are created and owned by the Manager at
runtime:

```mermaid
flowchart TB
  subgraph HUB["mavlink_hub"]
    direction TB
    UI["UI"]
    APP["Application"]
    MGR["Manager"]

    UI -->|"AppServiceCommand / CommandResult"| APP
    APP -->|"IManager"| MGR
  end

  subgraph SDK["EXTERNAL: mavlink_hub_sdk"]
    AG["Agents"]
  end
  
  subgraph mavlink_endpoint["EXTERNAL: mavlink_endpoint"]
    EP["Mavlink Endpoints"]
  end


  MGR -->|"owns + drives<br>Provides MavlinkEndpointUser"| AG
  MGR -->|"owns + drives"| EP

```

*"EXTERNAL: <package>" boxes: packages not developed in mavlink_hub; their instances are managed
inside the hub runtime by the Manager.*

**Component responsibilities:**

- **UI** — the operator-facing front end. Model/view split: `CliUiController`
  (framework-agnostic model) and `CliUiHandler` (the ftxui view + thread).
- **Application** — the composition root and command front end. Holds `App`, `AppService`
  (the `AppServiceCommand`/`IManager` mediator), `LibLoader` (dlopen plugin loading), and the
  startup/shutdown wiring.
- **Manager** — the domain core. Owns the live agent and endpoint instances and is their
  lifecycle factory, backed by the plugin-definition registries. Exposes everything through
  the `IManager` interface.
- **Agents** *(external: mavlink_hub_sdk)* — the plugin surface. Holds the SDK `Agent`/`AgentDefinition`
  abstractions and the concrete hub glue (`ManagerResourceRequester`, `MavlinkEndpointUser`)
  that lets an agent request and use endpoints.
- **Mavlink Endpoints** *(external: `mavlink_endpoint`)* — the endpoint surface. Wraps
  `MavlinkEndpoint` and its supporting types, which sit on top of `byte_transport`.

**Note on the code layout:** these components are *conceptual* C4 boundaries, and the code was
written before this architecture was documented, so the mapping is not one-to-one with the
folder layout. In particular, the code keeps the UI and the rest of the app together under
`src/app/` (with `ui_handler/` holding the UI part), and `src/manager/` is a standalone folder
that this document groups under the **Manager** component. The physical layout is authoritative
and is described in §4.

> **Note on "Agents" and "Mavlink Endpoints":** the `Agent`/`AgentDefinition` classes come from
> the SDK and `MavlinkEndpoint` from `mavlink_endpoint`, so neither is developed in mavlink_hub.
> They are drawn outside the container box to make that clear. Their *instances* are nevertheless
> created and owned by the **Manager** inside the hub runtime — an agent is loaded as a plugin
> `.so`, and the endpoints it reaches are managed by the Manager. They are the hub's *integration
> surfaces*: the two ways the hub reaches the outside world.

---

## Level 3 — Classes

This level zooms into the classes inside each component. `IManager`/`Manager`/`ManagerImpl`
and similar interface/concrete/implementation trios are each represented by a single entry.

### 3.1 Manager Component

`src/manager/` is the heart of the hub: it owns live **mavlink endpoints** and live
**agents** and exposes them through the **Manager** service. It also owns the
`agent_registry` (`src/agent_registry/`), the capability-separated store of agent-plugin
definitions that back the live agents.

#### 3.1.1 Manager

The service that owns and drives the hub's live endpoints and agents. It is the factory and
lifecycle owner of both, and the single entry point through which the rest of the application
manages them. To create agents and endpoints it needs the **agent registry** (to look up agent
definitions) and the **transport registry** (to resolve how an endpoint connects), both accessed
through read-only user views.

Its operations fall into five groups:

- **Plan management** — `validatePlan`, `executePlan`: pre-check and apply a bulk user plan.
- **Endpoint queries** — `getMavlinkEndpointList`, `getMavlinkEndpointState`,
  `getMavlinkEndpointStateAll`.
- **Agent queries** — `getAgentList`, `getAgentState`, `getAgentStateAll`.
- **Type queries** — `getAgentsAndEndpointsTypeAll`: the type of every registered agent and
  endpoint, keyed by name. An agent's type is the registry key captured on a successful
  `addAgent()` (and kept unchanged by `editAgent()`); an endpoint's type is the transport
  captured on its last successful `connectMavlinkEndpoint()` (kept across disconnects and
  failed reconnects, starting at `-` until the first connect). This backs the overview's
  Type column.
- **Endpoint mutations** — `validateMavlinkEndpointConfig`, `addMavlinkEndpoint`,
  `connectMavlinkEndpoint`, `disconnectMavlinkEndpoint`, `removeMavlinkEndpoint`,
  `createMavlinkEndpointUser`, `removeMavlinkEndpointUser`, `getMavlinkEndpointUserList`.
- **Agent mutations** — `validateAgentConfig`, `addAgent`, `editAgent`, `startAgent`,
  `stopAgent`, `removeAgent`.

#### 3.1.2 AgentRegistry

The capability-separated store of agent-plugin definitions. It holds `AgentDefinition`
objects **non-owning** (the definitions are owned by the plugin libraries) and exposes two
access levels so components that only need to look things up never get the ability to mutate:
a read-only **user** view and a read-write **admin** view.

- `addAgentDefinition`, `removeAgentDefinition` — register/unregister a definition (admin).
- `createUser` — create a new read-only user view.
- `operator[]`, `showRegistered`, `isRegistered` — read-only lookups (inherited user view).

#### 3.1.3 AgentRegistryUser

The read-only user view over the AgentRegistry's backing store. It shares the live data but
cannot mutate it, and is what the **Manager** is given to look up definitions.

- `operator[]` — look up a definition by key.
- `showRegistered` — list the registered keys.
- `isRegistered` — test whether a key exists.

#### 3.1.4 ManagerResourceRequester

Injected into every **agent** the Manager creates. Through it an agent can ask the Manager for
whatever resource it needs (such as a mavlink endpoint) **without holding a concrete Manager
reference**.

- `requestMavlinkEndpoint` — ask the Manager for a mavlink endpoint, returning an
  `IMavlinkEndpointUser`.

#### 3.1.5 MavlinkEndpointUser

The handle the **Manager** gives to an agent when the agent asks for an endpoint through its
`ManagerResourceRequester`. It is a safe wrapper around a live endpoint, exposing only what an
agent needs to talk and listen.

- `createListener` — subscribe to incoming mavlink packets.
- `writeMessage` — send a mavlink message.
- `getState` — read the endpoint's connection state.
- `getNumOfListener` — count the current listeners.

### 3.2 Application Component

`src/app/` is the composition root and command front end. It wires the domain (Manager) to the
UI, loads plugins at startup, and dispatches user commands.

#### 3.2.1 App

The composition root. It constructs the registries, gives the read-only views to the
**Manager** and the admin views to the **LibLoader**, then assembles `AppService` and the UI
handler, and drives the runtime flow.

The diagram below shows how class instances are passed to other class instances — each arrow is
a **constructor injection**, handing one instance into another's constructor (the arrow's label
states what is passed):

```mermaid
flowchart TB
    AR["AgentRegistry (admin store)"]
    TR["TransportRegistry (admin store)"]

    AR -->|"createUser() → read-only view"| ARU["AgentRegistryUserAccess (read-only)"]
    TR -->|"createUser() → read-only view"| TRU["TransportRegistryUserAccess (read-only)"]

    AR -->|"passes itself (admin)"| LL["LibLoader (admin access)"]
    TR -->|"passes itself (admin)"| LL

    ARU -->|"passes read-only view"| MGR["Manager (read-only access)"]
    TRU -->|"passes read-only view"| MGR

    MGR -->|"passes Manager"| AS["AppService"]
    LL -->|"passes LibLoader"| AS

    AS -->|"passes AppService"| CliUiHandler["CliUiHandler"]
```

**Runtime flow (`App::run`):**
1. `startup::parseArgs(argc, argv)` → `AppConfig` (or help/fatal-error exit).
2. `startup::applyConfig(config, lib_loader, app_service)` — loads plugins, optionally
   loads/applies a startup plan.
3. `signal_handler.start()` — blocks SIGINT/SIGTERM in the main thread and launches a
   dedicated `sigwait()` thread, *before* the UI thread exists, so it takes precedence over
   FTXUI's own signal handlers.
4. `cli_handler.start()` — spawns the ftxui UI thread.
5. `shutdown_controller.waitForShutdownSignal()` — blocks the main thread until shutdown is
   requested (by the CLI quit path or by a SIGINT/SIGTERM handled by the signal thread).
6. `cli_handler.stop()` — joins the UI thread (restores the terminal via FTXUI's cooperative
   `App::Exit()` path), returns `0`.
7. `signal_handler.stop()` — joins the `sigwait()` thread and restores the signal mask.

A commented-out `HttpRequestHandler` in `App::run` indicates a planned second UI/command
handler.

#### 3.2.2 AppService

The mediator between the UI and the **Manager**. It receives a `AppServiceCommand`, dispatches to the
appropriate Manager operation (or plugin loader), and returns a `CommandResult`. It tracks the
currently loaded `UserPlan`.

- `executeCommand` — dispatch a single user command (a large switch over the command type).

#### 3.2.3 Startup

Startup is split into an argument parser and an app configurator.

- **`ArgsParser`** — parses the command line (`-c/--config <path>`) with CLI11, loads and
  validates the JSON config file, and returns a `ParseResult { status, exit_code,
  optional<AppConfig> }`. Function: `parseArgs(argc, argv)`.
- **`AppConfigurator`** — applies a validated `AppConfig`: loads the configured agent/transport
  libraries via the `LibLoader`, optionally loads a startup plan, and (if configured) applies
  it. Function: `applyConfig(config, lib_loader, app_service)`.

#### 3.2.4 LibLoader

Loads agent and transport plugin shared libraries at runtime (`dlopen`) and registers their
definitions into the registries using **admin** access. `LibInfo` (`{ name, path, sym }`)
describes a plugin to load.

- `loadAgentLib`, `loadTransportLib` — load a plugin library and register its definition.

#### 3.2.5 SignalHandler

Owns SIGINT/SIGTERM so the process can shut down gracefully, instead of dying to a re-raised
signal through FTXUI's own handlers. It is a dedicated, opt-in component:

- `start` — blocks the handled signals in the calling thread (so every thread created
  afterwards, including the FTXUI UI thread, inherits them blocked) and launches a thread that
  blocks in `sigwait()`. When a termination signal arrives it is consumed by `sigwait()` (never
  by a handler) and `requestShutdown()` is called from that normal thread context, so it is safe
  to lock a mutex here (no async-signal-safety issue).
- `stop` — wakes and joins the `sigwait()` thread and restores the calling thread's signal mask.

Because the signals are blocked everywhere, FTXUI's `RecordSignal` handler never runs, so its
re-raise-and-die exit path is bypassed; instead the cooperative `cli_handler.stop()` →
`App::Exit()` path restores the terminal. See the Shutdown & Exit Policy (§3.2.7). The wiring is
opt-in — only `App::run()` starts it, so it stays off in unit-test and shared-library contexts.

#### 3.2.6 ShutdownController (extended note)

The `ShutdownController` is a single-latch primitive (`std::mutex` + `condition_variable`). It
is now driven by **two independent OR-style producers**: the CLI UI (user quits / UI thread
ends) and the `SignalHandler` (a SIGINT/SIGTERM delivered to the process). Both call
`requestShutdown()` and wake the same `waitForShutdownSignal()`. It composes unchanged — no
multi-producer machinery was added.

- `requestShutdown` — signal that shutdown is requested.
- `waitForShutdownSignal` — block until shutdown is requested.

#### 3.2.7 Shutdown & Exit Policy

`mavlink_hub` always exits through the same cooperative teardown regardless of what triggered
shutdown:

- **CLI quit = app exit.** When the user quits the UI (or the UI thread ends abnormally), the
  `CliUiHandler`/`CliRoutine` calls `requestShutdown()`. This is the original shutdown trigger.
- **SIGINT/SIGTERM.** A `SIGINT` or `SIGTERM` delivered to the process (e.g. `kill -TERM <pid>`)
  is handled by the `SignalHandler` `sigwait()` thread, which also calls `requestShutdown()`.
  This is a second, independent trigger on the same latch.
- **Coordination with FTXUI.** `App::run()` starts the `SignalHandler` *before*
  `cli_handler.start()`, so the signals are blocked in this thread (and inherited by the UI
  thread) before FTXUI installs its own handlers. FTXUI may still install `RecordSignal`, but
  because the signals are blocked everywhere, the handler never runs; `sigwait()` consumes the
  signal instead, so FTXUI's "re-raise and die" path (which would kill the process with e.g.
  130 for SIGINT without running teardown) is never taken.
- **Teardown order (the same, from any trigger):**
  1. `shutdown_controller.waitForShutdownSignal()` returns.
  2. `cli_handler.stop()` — waits for any in-flight command, then `App::Exit()` posts an exit to
     the UI loop, whose clean `PostMain()`/`Uninstall()` restores the terminal (raw mode off,
     normal screen, original termios).
  3. `signal_handler.stop()` — wakes/joins the `sigwait()` thread and restores the signal mask.
  4. `App::run()` returns `0`, so the process exits cleanly.

Note: signal handling is deliberately **off** unless explicitly enabled (only the application
path, `App::run()`, starts it), so the unit-test and shared-library contexts are never affected.

### 3.3 UI Component

The operator-facing front end with a clean **Model/View** separation: a framework-agnostic
controller (model) and an ftxui handler (view).

#### 3.3.1 CliUiController

The framework-agnostic model/state of the UI (unit-testable). It derives the user-facing command
menu as a single `std::array<CliCommandDescriptor, 8>` from the canonical
`appServiceCommandDescriptors()` table (each entry selected by indexing the table with its own
`AppServiceCommandType` and wrapped in a UI-owned `CliCommandDescriptor`), tracks the
selected/committed command and its payload,
executes commands **asynchronously on a worker thread**, and stores the resulting `CommandResult`.
Each `CliCommandDescriptor` carries its own dispatch `type`, display `name`, and payload metadata,
so the menu needs no separate index map and no parallel names container. The controller holds exactly
one self-describing command container. Only the eight user-executable commands appear in the menu; the
rest of the canonical table stays supported by `AppService`.

- `commandDescriptors` — the single `std::array<CliCommandDescriptor, 8>` (one per menu entry).
  `selectedCommand`, `commitCommand`, `payload`, `setPayload`, `clearPayload` — model state for the
  command menu and payload.
- `executeCurrentCommand`, `commandResult`, `executing`, `joinExecution` — async execution on a
  worker thread.
- `setOnUpdate` — register a callback triggered when the state changes (used to redraw).
- `clearResult` — clear the stored result.
- `updateOverviewData` — programmatically fetches the agents'/endpoints' lists, statuses, each
  agent's report, and the agents'/endpoints' types (via `IAppService::executeCommand` for
  `GET_AGENT_STATUS_ALL`, `GET_AGENT_REPORT_ALL`, `GET_ENDPOINT_STATUS_ALL`, and
  `GET_AGENTS_AND_ENDPOINTS_TYPE_ALL`) and repopulates `agentRows()`/`endpointRows()`, including
  each row's Type cell.
  It does **not** go through the committed-command execution path and leaves the user-command state
  untouched. It is the single report-surfacing path reused by both the startup population and the
  live periodic refresh.
- `agentRows`, `endpointRows` — return a **snapshot copy** of the overview rows taken under an
  internal mutex, so the view can read them race-free even while the periodic refresh worker is
  repopulating them.
- `reportRefreshPeriod`, `reportRefreshPeriodAtMin`, `reportRefreshPeriodAtMax`,
  `increaseReportRefreshPeriod`, `decreaseReportRefreshPeriod` — the live report-refresh period
  (milliseconds, default 1000), adjustable in 100 ms steps within [100, 5000] ms via the '-'/'+'
  buttons; at a bound the corresponding step is a no-op and the bound flag is set.
- `startPeriodicRefresh`, `stopPeriodicRefresh` — lifecycle of the periodic report-refresh worker
  thread. The worker waits the current period, calls `updateOverviewData()` (the same report-surfacing
  path as the on-demand/startup population), then invokes `on_update` so the view redraws. Changing the
  period while running wakes the worker so it adopts the new cadence promptly; `stopPeriodicRefresh`
  (also called by the destructor) stops and joins it cleanly. Because all overview-row writes go
  through the row mutex and the worker keeps command I/O off the UI thread, periodic and on-demand
  refreshes do not conflict and the UI never stalls.

#### 3.3.2 CliUiHandler

The **ftxui** view. It builds the component tree (command menu, payload input, action buttons,
status bar, result pane), owns the UI thread, and drives the ftxui event loop. The FTXUI `Menu`
widget needs a stable `std::vector<std::string>`, so the handler projects the command display names
from the controller's single `CliCommandDescriptor` array into its own `command_entries` member;
the controller model itself holds only the one command container.

- `start`, `stop` — manage the UI thread. `start` also kicks off the controller's periodic
  report-refresh worker; `stop` tears it down first so it stops re-querying after the view is gone.
- `getResult` — currently a stub.

**Layout rows:** title bar; the command/login row (command pane + command result pane); the **Report
Refresh Period** control row (`Report Refresh Period: - <value> ms +`); the **overview** row (Agent
List + Endpoint List tables); the application status bar.

**User command flow:** menu selection → `commitCommand` → payload input → "Execute Command" →
`executeCurrentCommand()` builds a `AppServiceCommand{type, payload}` → worker thread calls
`app_service.executeCommand(cmd)` → result stored + `onUpdate()` triggers a redraw.

**Live report refresh flow:** the controller's periodic worker re-queries agents at the selected period
(via `updateOverviewData()`), then `onUpdate()` posts a redraw to the ftxui loop; the '-' / '+' buttons
adjust the period in the controller (dimmed/no-op at the bounds).

### 3.4 Types Component

Data types shared by the application and UI layers (`app/types/`).

- **`AppServiceCommand`** — `{ AppServiceCommandType cmd_type; std::string payload; }`: one user request.
- **`AppServiceCommandType`** — 26 command enumerators (plan lifecycle, status, endpoint management,
  agent management, and the agents/endpoints type query).
- **`AppServiceCommandDescriptor`** — `{ AppServiceCommandType type; std::string_view name; bool
  requires_payload; std::string_view payload_hint; }`: describes a command for the UI menu.
- **`appServiceCommandDescriptors()`** — returns the canonical
  `const std::array<AppServiceCommandDescriptor, kAppServiceCommandCount>&` table (one entry per
  enumerator, guarded by `static_assert`), exposing `kCommands` directly. It is the single source of
  truth for command names and payload metadata; `CliUiController` derives its menu (the eight
  user-executable commands, selected from it one by one by `AppServiceCommandType`) from it, so the
  controller never re-declares descriptor metadata as literals.
- **`CliCommandDescriptor`** — `{ AppServiceCommandType type; std::string name; bool
  requires_payload; std::string payload_hint; std::string description; }`: a UI-owned,
  self-describing command entry mirroring `AppServiceCommandDescriptor` (with an owned `name`
  string and a `description` derived from the descriptor by default, with an optional
  non-empty override). A single `std::array` of these is the
  controller's one command representation; `CliUiHandler` renders each `name` in the menu and
  dispatches by `type`.
- **`CommandResult`** — `{ bool success; std::vector<std::string> message; std::string
  data; }`: the outcome of a command.
- **`AppConfig`** — `{ agent_lib_list, transport_lib_list, path_to_extra_lib_list,
  path_to_startup_user_plan, apply_user_plan_on_startup }`: the startup configuration.

### 3.5 Common Component

Small shared utilities used across the hub (`common/`).

- **`JsonUtils`** (`common/json_utils/`) — the central JSON bridge (via `jsoncons`). Free
  functions convert between JSON and domain types: `fstreamToAppConfig`, `fstreamToUserPlan`,
  `stringToUserPlan`, `fstreamToLibList`, plus JSON-string encoders/decoders for execution results,
  agent/endpoint states, and agent reports (e.g. `agentReportListToJsonString`/
  `agentReportListFromJsonString` for the `agent_report_list` shape the periodic refresh consumes).
  `agentAndEndpointTypeListToJsonString`/`agentAndEndpointTypeListFromJsonString` handle the
  `{ "agents": [{name, type}...], "endpoints": [{name, type}...] }` shape behind the overview's
  Type column.
  Honors `DISCARD` vs `BEST_EFFORT` policies when parsing lists.
- **`OperationResult`** (`common/types/`) — the universal result type
  `{ bool success = true; std::vector<std::string> messages; }` with `merge()` (ANDs success,
  concatenates messages). The building block of `ExecutionResultList`.

---

## 4. Directory Layout

```
mavlink_hub/
├── CMakeLists.txt
├── external/                      # vendored header-only deps (committed)
│   ├── cli11-2.7.2/               # command-line parsing (CLI11.hpp)
│   ├── jsoncons-1.9.0/            # JSON library (header-only)
│   └── ftxui-7.0.3/               # terminal UI (amalgamated ftxui.hpp/.cpp)
├── include/mavlink_hub/           # reserved for public/installed headers (currently empty)
├── resources/json_schemas/        # JSON schemas for user-command payloads
├── src/
│   ├── main.cpp                   # entry point (mavlink_hub executable target)
│   ├── agent_registry/            # AgentRegistry + Admin/User access
│   ├── manager/                   # Manager, plan execution, endpoint users
│   │   └── mavlink_endpoint_user/ # MavlinkEndpointUser (agent-facing endpoint handle)
│   ├── app/                       # application layer (composition root, UI, startup)
│   │   ├── app_service/
│   │   ├── lib_loader/
│   │   ├── shutdown_controller/
│   │   ├── signal_handler/
│   │   ├── startup/
│   │   ├── types/
│   │   └── ui_handler/
│   └── common/                    # JsonUtils, OperationResult
└── test/                          # GTest + mock libraries
```

Headers are colocated next to their `.cpp` files (e.g. `src/manager/Manager.h` next to
`Manager.cpp`). Both `src/` and `include/` are exposed as include directories on every target.

---

## 5. Build & Dependency Layout

Dependencies are found via `CMAKE_PREFIX_PATH` (external SDK packages installed under
`${HOME}/Creativity/devel-lib/pendarlab/<pkg>/<ver>`) plus `MAVLINK_HEADER_DIR` for the raw
mavlink headers. Vendored deps (`cli11`, `jsoncons`, `ftxui`) are committed and added as
per-target include dirs.

| CMake target | Output (SHARED) | Links |
|---|---|---|
| `MavlinkHubAgentRegistry` | `pendarlab-mavlink_hub_agent_registry` | SDK |
| `MavlinkHubManager` | `pendarlab-mavlink_hub_manager` | SDK, MavlinkEndpoint, AgentRegistry |
| `MavlinkHubShutdownController` | `pendarlab-mavlink_hub_shutdown_controller` | SDK |
| `MavlinkHubSignalHandler` | `pendarlab-mavlink_hub_signal_handler` | ShutdownController, Threads |
| `MavlinkHubStartupArgsParser` | `pendarlab-mavlink_hub_startup_args_parser` | SDK, JsonUtils, cli11 |
| `MavlinkHubStartupAppConfigurator` | `pendarlab-mavlink_hub_startup_app_configurator` | SDK, JsonUtils |
| `MavlinkHubCliUiController` | `pendarlab-mavlink_hub_cli_ui_controller` | SDK, Threads |
| `MavlinkHubCliUiHandler` | `pendarlab-mavlink_hub_cli_ui_handler` | SDK, CliUiController, ftxui, Threads |
| `MavlinkHubLibLoader` | `pendarlab-mavlink_hub_lib_loader` | SDK |
| `MavlinkHubJsonUtils` | `pendarlab-mavlink_hub_json_utils` | SDK, MavlinkEndpoint, jsoncons |
| `MavlinkHubAppService` | `pendarlab-mavlink_hub_app_service` | ShutdownController, ArgsParser, CliUiHandler, LibLoader, JsonUtils, SDK |
| `MavlinkHubApp` | `pendarlab-mavlink_hub_app` | Manager, ShutdownController, SignalHandler, ArgsParser, AppConfigurator, CliUiHandler, AppService, SDK |
| `mavlink_hub` (executable) | `mavlink_hub` | MavlinkHubApp |

The `mavlink_hub` main executable target (`mavlink_hub`, from `src/main.cpp`, linking `MavlinkHubApp`)
builds alongside the libraries and tests.

Install rules are limited to the runnable application: `cmake --install` puts
`mavlink_hub` in `bin/` and every `pendarlab-mavlink_hub_*` library in `lib/`,
with relocatable install RPATHs (`$ORIGIN/../lib` for the executable, `$ORIGIN`
for the libraries). Dependency packages, headers, CMake package configs, test
executables, and the mock plugin libraries are not installed. See the README
[Install](../README.md#install) section for the configure/build/install flow and
for how the installed executable resolves the dependency libraries at runtime.

---

## 6. Tests & Mocks

GTest executables are run directly from the build dir (no ctest). Two kinds of mocks:

**dlopen plugin mocks (SHARED):**
- `MavlinkHubMockAgent` (`test/mock_agent/`) — exports `getMockAgentDefinition()`.
- `MavlinkHubMockByteTransport` (`test/mock_byte_transport/`) — exports
  `getMockTransportDefinition()`.

**Header-only fakes (INTERFACE):**
- `MavlinkHubMockLibLoader` (`test/mock_lib_loader/MockLibLoader.h`) — fake of `ILibLoader`.
- `MavlinkHubMockAppService` (`test/mock_app_service/MockAppService.h`) — fake of `IAppService`.

| Test executable | Covers |
|---|---|
| `MavlinkHubManagerTest` | Manager: endpoint/agent lifecycle, plans (DISCARD/BEST_EFFORT), refcounting, resource requester |
| `MavlinkHubAgentRegistryTest` | **Stub** (no real tests yet) |
| `MavlinkHubLibLoaderTest` | dlopen plugin loading (success/bad symbol/bad path) |
| `MavlinkHubJsonUtilsTest` | JSON plan parsing + status encoders |
| `MavlinkHubStartupAppConfiguratorTest` | `applyConfig` wiring |
| `MavlinkHubStartupArgsParserTest` | CLI11 arg parsing |
| `MavlinkHubCliUiControllerTest` | Controller model (dispatch, async, callbacks) |
| `MavlinkHubAppServiceCommandDescriptorTest` | Command descriptor table integrity |
| `MavlinkHubSignalHandlerTest` | SIGINT/SIGTERM trigger cooperative shutdown; off unless explicitly started |
| `MavlinkHubAppServiceTest` / `MavlinkHubAppTest` | Declared but **incomplete** (no `target_link_libraries`) |
| `MavlinkHubCliUiPreview` | Manual TUI preview (not a test) |

---

## 7. Current State & Known Gaps

The project is mid-development. Notable observations:

- `AppService::executeCommand` has many **stub** cases (most endpoint/agent commands,
  `GET_CURRENT_PLAN`, `GET_STATUS`).
- `include/mavlink_hub/` is **empty** — reserved for future public/installed headers; all
  headers currently live next to their `.cpp` files.
- `removeMavlinkEndpoint` does not proactively disconnect or check user refcounts before
  removal; `removeAgent` does not stop the agent before erasing (state is just recorded).
- `AgentRegistry` stores non-owning `reference_wrapper<const AgentDefinition>` — definitions
  are owned by plugin libraries, so unloading a plugin could dangle the references.
- The `HttpRequestHandler` is planned but not yet active.
- `CliUiHandler::getResult()` is a stub.
