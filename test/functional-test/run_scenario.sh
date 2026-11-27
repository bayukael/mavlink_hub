#!/usr/bin/env bash
#
# run_scenario.sh — launch mavlink_hub with the fixture config for a scenario,
# in the foreground, so the operator can inspect and interact with the TUI.
#
# Each scenario only differs in the config (or absence of one) it passes. This
# script materializes the fixture config (substituting the build-dir mock-library
# and user-plan paths) and runs the hub with it. The operator observes the TUI,
# exercises it as described in docs/functional-test.md, and quits (Ctrl-C).
#-----------------------------------------------------------------------------
# USAGE
#   run_scenario.sh <A|B|C|D|E|F|G|H|I|J> [--build-dir <dir>]
#
# SCENARIOS
#   A    no config                      -> TUI opens, empty overview
#   B    nonexistent config path
#   C    unparseable JSON config
#   D    plan specified, apply=false    -> TUI opens, empty overview
#   E    plan applied, empty lib lists  -> TUI opens, empty overview
#   F    plan applied, filled lib lists -> TUI opens, filled overview
#   G    plan applied, 8 agents/7 transports -> commands + overview checks
#   H    plan path does not exist       -> no crash
#   I    plan file is unparseable       -> no crash
#   J    plan file missing required fields -> no crash
#
# OPTIONS
#   --build-dir <dir>  CMake build tree containing `mavlink_hub` + the mock libs.
#                      Default: <repo-root>/build.
#-----------------------------------------------------------------------------

set -u

# ---------------------------------------------------------------------------
# Locate the repository root: this script lives at <root>/test/functional-test/
# ---------------------------------------------------------------------------
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"

BUILD_DIR=""
SCENARIO=""

usage() {
  # Print the USAGE block from the header comment (single source of truth).
  awk '/^# USAGE$/{on=1;next} /^#----/{if(on) exit} on{sub(/^# ?/,""); print}' "$0"
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --build-dir) BUILD_DIR="$2"; shift ;;
    -h|--help) usage; exit 0 ;;
    -*) echo "run_scenario.sh: unknown option: $1" >&2; usage; exit 2 ;;
    *) SCENARIO="${1:-}" ;;
  esac
  shift
done

# ---------------------------------------------------------------------------
# Validate / normalize the scenario first (report an unknown scenario even if
# the executable is missing).
# ---------------------------------------------------------------------------
case "$SCENARIO" in
  A|a) S=A ;;
  B|b) S=B ;;
  C|c) S=C ;;
  D|d) S=D ;;
  E|e) S=E ;;
  F|f) S=F ;;
  G|g) S=G ;;
  H|h) S=H ;;
  I|i) S=I ;;
  J|j) S=J ;;
  *)
    echo "run_scenario.sh: unknown scenario '$SCENARIO'" >&2
    usage; exit 2 ;;
esac

# ---------------------------------------------------------------------------
# Resolve build artifacts.
# ---------------------------------------------------------------------------
if [[ -z "$BUILD_DIR" ]]; then
  BUILD_DIR="$REPO_ROOT/build"
fi
BIN="$BUILD_DIR/mavlink_hub"
AGENT_LIB="$BUILD_DIR/libMavlinkHubMockAgent.so"
TRANSPORT_LIB="$BUILD_DIR/libMavlinkHubMockByteTransport.so"

if [[ ! -x "$BIN" ]]; then
  echo "run_scenario.sh: cannot find executable '$BIN'." >&2
  echo "Build mavlink_hub first, then pass --build-dir <dir> (default <repo-root>/build)." >&2
  exit 2
fi

# ---------------------------------------------------------------------------
# Materialize a config fixture by substituting absolute paths. Fixtures use
# @MOCK_AGENT_LIB@ / @MOCK_TRANSPORT_LIB@ / @USER_PLAN_PATH@ placeholders so they
# are build-dir / cwd independent.
# ---------------------------------------------------------------------------
FIXTURES="$SCRIPT_DIR/fixtures"
PLAN_PATH="$FIXTURES/user_plan.json"

# fill_config <fixture> [<plan-file>] — substitute absolute paths into a config
# template. The user-plan path defaults to user_plan.json; pass another plan file
# (e.g. user_plan_g.json) for scenarios that use a different plan.
fill_config() {
  local fixture="$1"
  local plan="${2:-user_plan.json}"
  local out; out="$(mktemp)"
  sed -e "s|@MOCK_AGENT_LIB@|$AGENT_LIB|" \
      -e "s|@MOCK_TRANSPORT_LIB@|$TRANSPORT_LIB|" \
      -e "s|@USER_PLAN_PATH@|$FIXTURES/$plan|" "$fixture" > "$out"
  printf '%s' "$out"
}

echo
echo "=========================================================="
echo " Scenario: $S"
echo " Running:  mavlink_hub"
echo " Inspect the TUI, exercise it per docs/functional-test.md,"
echo " then quit (Ctrl-C)."
echo "=========================================================="
echo

case "$S" in
  A)
    exec "$BIN"
    ;;
  B)
    exec "$BIN" -c "$BUILD_DIR/no_such_config_file.json"
    ;;
  C)
    exec "$BIN" -c "$FIXTURES/scenario_c_unparseable_config/unparseable_app_config.json"
    ;;
  D)
    exec "$BIN" -c "$(fill_config "$FIXTURES/scenario_d_plan_not_applied/app_config.json")"
    ;;
  E)
    exec "$BIN" -c "$(fill_config "$FIXTURES/scenario_e_plan_applied_empty_libs/app_config.json")"
    ;;
  F)
    exec "$BIN" -c "$(fill_config "$FIXTURES/scenario_f_plan_applied/app_config.json")"
    ;;
  G)
    exec "$BIN" -c "$(fill_config "$FIXTURES/scenario_g_plan_applied/app_config.json" user_plan_g.json)"
    ;;
  H)
    exec "$BIN" -c "$(fill_config "$FIXTURES/scenario_h_missing_plan/app_config.json" no_such_plan.json)"
    ;;
  I)
    exec "$BIN" -c "$(fill_config "$FIXTURES/scenario_i_unparseable_plan/app_config.json" scenario_i_unparseable_plan/unparseable_plan.json)"
    ;;
  J)
    exec "$BIN" -c "$(fill_config "$FIXTURES/scenario_j_incomplete_plan/app_config.json" scenario_j_incomplete_plan/incomplete_plan.json)"
    ;;
esac
