# AI Usage Report - Phases 1 and 2

**Tool used:** Gemini

### Phase 1: Filtering and String Parsing
**What I asked:** I needed a starting point for parsing the condition string using `strtok` (`parse_condition`) and matching it against the report data (`match_condition`).
**What I changed:** The AI initially tried to use `atoi` on all fields, including strings like the category. I manually adapted the code to differentiate between data types: I use `atoi` only for the "severity" field, and `strcmp` for string fields like "category".
**What I learned:** I understood how `strtok` modifies the original string by inserting null terminators, and I realized that in C, I always have to manually double-check data types before compiling AI-generated code.

### Phase 2: Processes and Signals
**What I asked:** 1. I asked for an example of how to use `sigaction` instead of the older `signal()` function, as required by the assignment restrictions.
2. I asked how to combine `fork()` and `exec()` to run the "rm -rf" command without destroying my main `city_manager` process.
**What I changed:** I integrated the logic to extract the monitor's PID from the hidden `.monitor_pid` file directly into my `add_report` function. I used `kill(pid, SIGUSR1)` to send the signal and added a manual check to log whether the notification was successful or not.
**What I learned:** I learned that functions from the `exec` family completely replace the calling process, which is why it's mandatory to use `fork()` first and `wait()` in the parent process. Also, I learned that using complex functions like `printf` inside signal handlers is unsafe, so I used `write()` directly on the standard output instead.