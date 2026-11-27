# Functional-test driver and fixtures

This directory supports the whole-system functional test documented in [`docs/functional-test.md`](../../docs/functional-test.md).

- **`run_scenario.sh`** — launches `mavlink_hub` with the config (or lack of one) for one scenario so an operator can inspect and drive the TUI. Run it from the repository root: `test/functional-test/run_scenario.sh <A|B|C|D|E|F|G|H|I|J> [--build-dir <dir>]`.
- **`fixtures/`** — the exact config/plan files each scenario uses:

  | Scenario | Fixture |
  |----------|---------|
  | C | `scenario_c_unparseable_config/unparseable_app_config.json` (broken JSON) |
  | D | `scenario_d_plan_not_applied/app_config.json` (plan set, `apply:false`) |
  | E | `scenario_e_plan_applied_empty_libs/app_config.json` (apply:true, empty libs) |
  | F | `scenario_f_plan_applied/app_config.json` (apply:true, filled libs) |
  | G | `scenario_g_plan_applied/app_config.json` (apply:true, filled libs) |
  | H | `scenario_h_missing_plan/app_config.json` (points at a nonexistent plan) |
  | I | `scenario_i_unparseable_plan/app_config.json` + `unparseable_plan.json` (broken JSON) |
  | J | `scenario_j_incomplete_plan/app_config.json` + `incomplete_plan.json` (missing fields) |
  | F plan | `user_plan.json` (one endpoint, one agent) |
  | G plan | `user_plan_g.json` (7 transports, 8 agents) |

  Scenarios A (no config) and B (nonexistent path) need no fixture: the runner passes no `-c` flag for A and a deliberately nonexistent path for B. Scenario H likewise points its plan path at a non-existent file (the runner passes a plan name that does not exist).

  Config fixtures are **templates**: the runner substitutes the absolute build-tree paths for the mock plugin libraries (`@MOCK_AGENT_LIB@`, `@MOCK_TRANSPORT_LIB@`) and the shared user plan (`@USER_PLAN_PATH@`) before running, so the same files work from any working directory and any build tree.
