# AI Usage Report - Phase 1

**Tool used:** Gemini

**Why I used it:** I used AI for the filtering part, specifically for the `parse_condition` and `match_condition` functions. I wanted a starting point for string manipulation in C.

### What I asked (Prompts):
1. How can I split a "field:operator:value" string into 3 parts using strtok?
2. I need a function to check if a report meets a condition, comparing severity as a number and category as text.

### What I changed:
The initially generated code used "atoi" on all fields. I manually changed the logic: if it's about severity, I convert it to int, but for category or inspector, I use strcmp to compare the strings. I also checked buffer sizes so the program wouldn't crash.

### What I learned:
I understood exactly how strtok "cuts" the original string. I realized that in C, you always have to manually check data types, because AI can generate code that is too generic and doesn't perfectly fit your structure.
