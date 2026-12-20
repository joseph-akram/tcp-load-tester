#!/bin/bash
# Each case: server mode, tester arguments, expected output line.
PORT=18473
BIN="$(dirname "$0")/../build"
pass=0
fail=0
check() {
    name=$1; server=$2; expect=$3; shift 3
    [ "$server" != none ] && { "$BIN/testserver" $PORT $server & pid=$!; sleep 0.2; }
    out=$("$BIN/loadtest" -p $PORT "$@" 2>&1)
    [ "$server" != none ] && { kill $pid; wait $pid 2>/dev/null; }
    if echo "$out" | grep -q -- "$expect"; then { echo "PASS  $name"; pass=$((pass+1)); }
    else echo "FAIL  $name"; echo "$out"; fail=$((fail+1)); fi
}
check "echo, normal"            echo   "^success=200$"     -n 200 -c 20
check "http 200"                http   "^success=100$"     -n 100 -m http
check "connect only"            echo   "^success=50$"      -n 50 -m connect
check "concurrency > requests"  echo   "^success=3$"       -n 3 -c 100
check "http 500"                error  "^err_response=10$" -n 10 -m http
check "timeout"                 silent "^err_timeout=5$"   -n 5 -c 5 -t 200
check "early close"             close  "^success=0$"       -n 10
check "nothing listening"       none   "^err_connect=10$"  -n 10
check "closed port message"     none   "^error: cannot connect" -n 5
check "bad concurrency"         none   "^error: concurrency" -c 0
check "bad number"              none   "^error: requests"    -n abc
check "bad HTTP path"           none   "^error: HTTP path"   -m http -d nope
result() { if [ "$1" = 0 ]; then echo "PASS  $2"; pass=$((pass+1)); else echo "FAIL  $2"; echo "$out"; fail=$((fail+1)); fi; }
val() { echo "$out" | sed -n "s/^$1=//p"; }
out=$("$BIN/test_stats" 2>&1); result $? "stats unit test (histogram, Welford)"
"$BIN/testserver" $PORT echo & pid=$!; sleep 0.2
out=$("$BIN/loadtest" -p $PORT -n 100 -r 200 -c 10 2>&1); kill $pid; wait $pid 2>/dev/null
[ "$(val success)" = 100 ] && [ "$(val target_rate)" = 200 ] && awk "BEGIN{exit !($(val duration_s) >= 0.45 && $(val duration_s) < 1.0)}"
result $? "open-loop rate limiting (-r 200 takes about 0.5 s)"
"$BIN/testserver" $PORT stall & pid=$!; sleep 0.2
out=$("$BIN/loadtest" -p $PORT -n 200 -r 200 -c 1 -t 5000 2>&1); kill $pid; wait $pid 2>/dev/null
awk "BEGIN{exit !($(val co_latency_p99_ms) > 300 && $(val latency_p99_ms) < 100)}"
result $? "coordinated omission: corrected p99 > 300 ms, measured p99 < 100 ms"
out=$( (ulimit -n 40; "$BIN/loadtest" -p $PORT -n 200 -c 100) 2>&1 )
if echo "$out" | grep -q "^error: could not create"; then echo "PASS  too many open files message"; pass=$((pass+1))
else echo "FAIL  too many open files message"; echo "$out"; fail=$((fail+1)); fi
echo "SUMMARY: $pass passed, $fail failed"
[ $fail -eq 0 ]
