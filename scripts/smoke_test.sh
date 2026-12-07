#!/usr/bin/env bash
# Black-box check of a running AeroFleet API.   Usage: scripts/smoke_test.sh [base_url]
set -euo pipefail

BASE_URL="${1:-http://localhost:8080}"

echo "Waiting for ${BASE_URL}/health ..."
for attempt in $(seq 1 30); do
  if curl -fsS "${BASE_URL}/health" >/dev/null 2>&1; then
    break
  fi
  if [ "${attempt}" -eq 30 ]; then
    echo "Service did not become healthy in time" >&2
    exit 1
  fi
  sleep 1
done

echo "health : $(curl -fsS "${BASE_URL}/health")"
curl -fsS "${BASE_URL}/aircraft"    | grep -q '"A400M-01"'   || { echo "A400M-01 missing" >&2; exit 1; }
curl -fsS "${BASE_URL}/stats"       | grep -q '"total":11'   || { echo "unexpected fleet size" >&2; exit 1; }
curl -s -o /dev/null -w '%{http_code}' "${BASE_URL}/aircraft/NOPE" | grep -q '^404$' || { echo "expected 404" >&2; exit 1; }
echo "Smoke test OK"
