#!/bin/bash
#
# testing.sh — integration tests for the Nuggets server
#
# Feeds crafted messages to the server via miniclient and checks
# responses. Tests argument validation, player/spectator join,
# movement, gold collection, and game over.
#
# Usage: bash testing.sh
#
# Requires:
#   - server binary built in this directory (run make first)
#   - miniclient built in ../support/
#   - a valid map file at ../maps/main.txt
#
# Team 2, CS50, Winter 2026

SERVER=./server
MINICLIENT=../support/miniclient
MAP=../maps/main.txt

# ── helpers ──────────────────────────────────────────────────────────────────

pass() { echo "PASS: $1"; }
fail() { echo "FAIL: $1"; }

# start the server in the background, wait briefly, then read its port
start_server() {
    $SERVER "$MAP" "$1" > /tmp/nuggets_server_out.txt 2>/tmp/nuggets_server_log.txt &
    SERVER_PID=$!
    sleep 0.5
    PORT=$(grep -oE '[0-9]{4,5}' /tmp/nuggets_server_out.txt | head -1)
    if [ -z "$PORT" ]; then
        echo "ERROR: could not read port from server output — is the server running?"
        kill $SERVER_PID 2>/dev/null
        exit 1
    fi
}

# send messages to the server and capture the response
send_msgs() {
    # $1 = output file, remaining args are messages to send line by line
    local outfile=$1; shift
    printf '%s\n' "$@" | $MINICLIENT localhost "$PORT" > "$outfile" 2>/dev/null &
    sleep 0.4
}

stop_server() {
    kill $SERVER_PID 2>/dev/null
    wait $SERVER_PID 2>/dev/null
    rm -f /tmp/nuggets_server_out.txt /tmp/nuggets_server_log.txt
}

# ── argument validation tests (no server needed) ─────────────────────────────

echo "========================================"
echo " Section 1: Argument validation"
echo "========================================"

echo ""
echo "--- Test 1: no arguments ---"
$SERVER 2>/dev/null
[ $? -ne 0 ] && pass "exits non-zero with no arguments" \
             || fail "should exit non-zero with no arguments"

echo ""
echo "--- Test 2: too many arguments ---"
$SERVER "$MAP" 42 extra 2>/dev/null
[ $? -ne 0 ] && pass "exits non-zero with too many arguments" \
             || fail "should exit non-zero with too many arguments"

echo ""
echo "--- Test 3: map file does not exist ---"
$SERVER /no/such/file.txt 2>/dev/null
[ $? -ne 0 ] && pass "exits non-zero with missing map file" \
             || fail "should exit non-zero with missing map file"

echo ""
echo "--- Test 4: seed is not a positive integer ---"
$SERVER "$MAP" 0 2>/dev/null
[ $? -ne 0 ] && pass "exits non-zero with seed=0" \
             || fail "should exit non-zero with seed=0"

$SERVER "$MAP" abc 2>/dev/null
[ $? -ne 0 ] && pass "exits non-zero with non-numeric seed" \
             || fail "should exit non-zero with non-numeric seed"

echo ""
echo "--- Test 5: valid startup with seed ---"
start_server 42
echo "  server running on port $PORT (pid $SERVER_PID)"
[ -n "$PORT" ] && pass "server started and announced port" \
               || fail "server did not announce a port"
stop_server

# ── network message tests ─────────────────────────────────────────────────────

echo ""
echo "========================================"
echo " Section 2: Network message handling"
echo "========================================"

start_server 42
echo "  server on port $PORT"

echo ""
echo "--- Test 6: PLAY with valid name ---"
send_msgs /tmp/t6.txt "PLAY Alice"
grep -q "^OK" /tmp/t6.txt \
    && pass "server sends OK to valid PLAY" \
    || fail "server did not send OK to valid PLAY"
grep -q "^GRID" /tmp/t6.txt \
    && pass "server sends GRID after PLAY" \
    || fail "server did not send GRID after PLAY"
grep -q "^GOLD" /tmp/t6.txt \
    && pass "server sends GOLD after PLAY" \
    || fail "server did not send GOLD after PLAY"
grep -q "^DISPLAY" /tmp/t6.txt \
    && pass "server sends DISPLAY after PLAY" \
    || fail "server did not send DISPLAY after PLAY"

echo ""
echo "--- Test 7: PLAY with empty name ---"
send_msgs /tmp/t7.txt "PLAY "
grep -q "^QUIT" /tmp/t7.txt \
    && pass "server sends QUIT for empty name" \
    || fail "server did not send QUIT for empty name"

echo ""
echo "--- Test 8: SPECTATE ---"
send_msgs /tmp/t8.txt "SPECTATE"
grep -q "^GRID" /tmp/t8.txt \
    && pass "server sends GRID to spectator" \
    || fail "server did not send GRID to spectator"
grep -q "^GOLD" /tmp/t8.txt \
    && pass "server sends GOLD to spectator" \
    || fail "server did not send GOLD to spectator"
grep -q "^DISPLAY" /tmp/t8.txt \
    && pass "server sends DISPLAY to spectator" \
    || fail "server did not send DISPLAY to spectator"

echo ""
echo "--- Test 9: unknown message type ---"
send_msgs /tmp/t9.txt "HELLO world"
grep -q "^ERROR" /tmp/t9.txt \
    && pass "server sends ERROR for unknown message" \
    || fail "server did not send ERROR for unknown message"

echo ""
echo "--- Test 10: spectator sends non-Q key ---"
send_msgs /tmp/t10.txt "SPECTATE" "KEY h"
grep -q "^ERROR" /tmp/t10.txt \
    && pass "server sends ERROR when spectator presses non-Q key" \
    || fail "server should send ERROR when spectator presses non-Q key"

echo ""
echo "--- Test 11: player KEY Q ---"
send_msgs /tmp/t11.txt "PLAY Bob" "KEY Q"
grep -q "Thanks for playing" /tmp/t11.txt \
    && pass "server sends correct QUIT when player presses Q" \
    || fail "server did not send correct QUIT for player KEY Q"

echo ""
echo "--- Test 12: spectator KEY Q ---"
send_msgs /tmp/t12.txt "SPECTATE" "KEY Q"
grep -q "Thanks for watching" /tmp/t12.txt \
    && pass "server sends correct QUIT when spectator presses Q" \
    || fail "server did not send correct QUIT for spectator KEY Q"

stop_server

# ── movement tests ────────────────────────────────────────────────────────────

echo ""
echo "========================================"
echo " Section 3: Movement"
echo "========================================"

start_server 99
echo "  server on port $PORT"

echo ""
echo "--- Test 13: valid movement keys (all 8 directions) ---"
send_msgs /tmp/t13.txt "PLAY Mover" "KEY h" "KEY l" "KEY j" "KEY k" \
                        "KEY y" "KEY u" "KEY b" "KEY n"
grep -q "^DISPLAY" /tmp/t13.txt \
    && pass "server sends DISPLAY updates after movement" \
    || fail "server did not send DISPLAY after movement"

echo ""
echo "--- Test 14: sprint (uppercase key) ---"
send_msgs /tmp/t14.txt "PLAY Sprinter" "KEY L"
grep -q "^DISPLAY" /tmp/t14.txt \
    && pass "server sends DISPLAY after sprint" \
    || fail "server did not send DISPLAY after sprint"

echo ""
echo "--- Test 15: unknown movement key ---"
send_msgs /tmp/t15.txt "PLAY Unknown" "KEY x"
grep -q "^ERROR" /tmp/t15.txt \
    && pass "server sends ERROR for unknown key" \
    || fail "server did not send ERROR for unknown key"

stop_server

# ── spectator replacement test ────────────────────────────────────────────────

echo ""
echo "========================================"
echo " Section 4: Spectator replacement"
echo "========================================"

start_server 7
echo "  server on port $PORT"

echo ""
echo "--- Test 16: second spectator replaces first ---"
# first spectator connects and stays
send_msgs /tmp/t16a.txt "SPECTATE"
sleep 0.2
# second spectator connects
send_msgs /tmp/t16b.txt "SPECTATE"
sleep 0.3
grep -q "replaced by a new spectator" /tmp/t16a.txt \
    && pass "first spectator receives replacement QUIT message" \
    || fail "first spectator did not receive replacement message"

stop_server

# ── malformed message robustness ──────────────────────────────────────────────

echo ""
echo "========================================"
echo " Section 5: Robustness"
echo "========================================"

start_server 5
echo "  server on port $PORT"

echo ""
echo "--- Test 17: malformed KEY message (no key character) ---"
send_msgs /tmp/t17.txt "PLAY Tester" "KEY"
# server should not crash — check it is still responding
send_msgs /tmp/t17b.txt "PLAY StillAlive"
grep -q "^OK" /tmp/t17b.txt \
    && pass "server still responds after malformed KEY message" \
    || fail "server may have crashed after malformed KEY message"

echo ""
echo "--- Test 18: message with no content ---"
send_msgs /tmp/t18.txt ""
send_msgs /tmp/t18b.txt "PLAY StillUp"
grep -q "^OK" /tmp/t18b.txt \
    && pass "server still responds after empty message" \
    || fail "server may have crashed after empty message"

stop_server

# ── cleanup ───────────────────────────────────────────────────────────────────

rm -f /tmp/t*.txt

echo ""
echo "========================================"
echo " All tests complete."
echo "========================================"