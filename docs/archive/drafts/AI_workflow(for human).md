# Step1

in opencode call /init reaserch code base and collect all details, example and caveats

This will write AGENTS.md in the root directory

# Step2

write AI_task.md like this

```
# Must read

1 read AGENTS.md
2 Read memory_list or journel_search for previous leanrings

# Must Rules

1 Ask uer for options and give your recommended options
2 plan before write code
3 Use Build.sh to test code or compile using cmake directly
4 Fix your own mistakes

# Goal 1
......
```

tell opencode to read AI_task.md and finish goal

# Step3

Use Ctrl + P and type compact session to let llm summerize session.

If needed, tell llm to use journel_write or memory_set to store the session in persistent memory md.

Ctrl + X, X to dump session into root directory, and copy dession md to documents directory

# Step4

Run ./Build.sh --Test to verify AI code, tell AI to fix any bugs

# Step5

Reapt with more features

0 draw brain storm quick plans many ideas, shoot down bad ideas and keep good ideas, fast, but solve pain points for project immediate needs, mid term, long term, and big picture

1 draw plan for next phase first under vibe coding and self critic plan and improve plan. 
2 impl based on plan then self critic impl and improve impl then dump impl to doc