#!/bin/bash

# Test subshell and bg job, see if kill works
if 0;then
  (
    timeout 30 bash -c "sleep 3 && echo hello"
    echo "finish"
  ) &
else
  timeout 30 bash -c "sleep 3 && echo hello" &
fi
job=$!
echo "Job PID: $job"
trap "echo 'Killing job $job'; kill $job" SIGINT SIGTERM
wait $job

#Result:
# Kill only work on bg job, not subshell