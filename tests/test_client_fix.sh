#!/bin/bash

echo "Testing client for segfault fix..."
echo "The client will run with a 3 second timeout."
echo "If it exits with code 124 (timeout), the fix is successful."
echo "If it exits with code 139 (segfault), the bug still exists."
echo ""

timeout 3 ./build/bin/client &
CLIENT_PID=$!

wait $CLIENT_PID
EXIT_CODE=$?

if [ $EXIT_CODE -eq 139 ]; then
    echo "❌ FAILED: Client crashed with segmentation fault (exit code 139)"
    exit 1
elif [ $EXIT_CODE -eq 124 ]; then
    echo "✅ SUCCESS: Client ran for 3 seconds without crashing (exit code 124)"
    exit 0
else
    echo "⚠️  Client exited with code: $EXIT_CODE"
    exit $EXIT_CODE
fi
