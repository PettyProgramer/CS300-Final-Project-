# CS 300: ABCU Course Planner

**Geoffrey Townsend**  
Southern New Hampshire University

## Portfolio projects

- [Project One: Runtime and memory analysis](ProjectOne_Analysis.pdf) compares a vector, a hash table, and a binary search tree for storing course records.
- [Project Two: C++ course planner](ProjectTwo.cpp) uses a binary search tree to organize the [sample course catalog](courses.csv).

## Reflection

### What problem was I solving?

If a student asked what they needed to take before CSCI400, an ABCU advisor would have to find that course in the catalog and then look up the title of each prerequisite. I built a program that gives the advisor all of that information in one search. It also lists the entire computer science curriculum, including the math course, in order by course number.

### How did I choose a data structure?

I compared how much time and memory each approach would take to load, search, and list the courses. A vector was simple to load, and a hash table could find an individual course quickly. What tipped the decision toward a binary search tree was the sorted list. An in-order traversal prints the courses in one pass without sorting them again. The tradeoff is that my tree can become unbalanced, making a search as slow as checking every course.

### How did I work through roadblocks?

PowerShell gave me two similar errors with different causes. First, it couldn't find `g++`. I added the compiler's folder to the session's `PATH`. Then the compiler ran but couldn't find `ProjectTwo.cpp`. The prompt showed I was in my home folder, so the fix was to switch to the project folder before compiling. I learned to check which program is reporting an error before changing my code.

### How has this changed the way I design software?

The sample file lists CSCI300 near the top, but one of its prerequisites, CSCI200, is on the last line. Checking each prerequisite as I read the file would have made a valid course look like an error. I built a temporary tree first and checked the prerequisites afterward. Now I plan for what should happen when a step fails, too. If a new file has a missing prerequisite, the advisor can still use the previous catalog.

### How has my coding style changed?

I pay more attention to keeping each rule in one place. For example, `courseKey` removes extra spaces and converts course numbers to uppercase for both file entries and keyboard input. That means `csci400` and `CSCI400` lead to the same record. I also use comments to explain decisions like delaying prerequisite checks, so someone updating the program knows why the order matters.

## Run the planner

Open a terminal in the folder containing `ProjectTwo.cpp` and `courses.csv`. With a C++11 compiler installed, use the commands for your system.

**Windows PowerShell**

```powershell
g++ -std=c++11 -Wall -Wextra ProjectTwo.cpp -o ProjectTwo.exe
.\ProjectTwo.exe
```

**Linux or macOS**

```sh
g++ -std=c++11 -Wall -Wextra ProjectTwo.cpp -o ProjectTwo
./ProjectTwo
```

Choose **1** and enter `courses.csv` to load eight courses. Choose **2** to print the sorted list, or **3** and enter `csci400` to see this result:

```text
CSCI400, Large Software Development
Prerequisites: CSCI301, CSCI350
    CSCI301, Advanced Programming in C++
    CSCI350, Operating Systems
```

Choose **9** to exit.
