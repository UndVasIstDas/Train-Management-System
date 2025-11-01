#p2 README

## Features Implemented
### Reading Input Files
- `mst` only accepts one command line parameter.
- `mst` correctly parses the input file and creates the train threads.

### Simulation
- `mst` outputs the correct time stamps.
- `mst` has no deadlocks and can complete in 1 minute.
- `mst` correctly enforces the one train on track rule.
- `mst` correctly enforces the only loaded trains rule.
- `mst` correctly enforces the priority rules.
    - `mst` correctly enforces the loading time and file order rules.
    - `mst` correctly enforces the direction rules.
- `mst` correctly enforces the anti-starvation rule.

Limitation: It is possible to two trains of the same loading time to not follow the direction rule if they are the only two trains in the input file.
An example input and the two possible outputs are shown below.
```bash
W 5 5
E 5 5
```
The expected output is
```bash
00:00:00.5 Train  0 is ready to go West
00:00:00.5 Train  1 is ready to go East
00:00:00.5 Train  0 is ON the main track going West
00:00:01.0 Train  0 is OFF the main track after going West
00:00:01.0 Train  1 is ON the main track going East
00:00:01.5 Train  1 is OFF the main track after going East
```
but the program can also output
```bash
00:00:00.5 Train  1 is ready to go East
00:00:00.5 Train  0 is ready to go West
00:00:00.5 Train  1 is ON the main track going East
00:00:01.0 Train  1 is OFF the main track after going East
00:00:01.0 Train  0 is ON the main track going West
00:00:01.5 Train  0 is OFF the main track after going West
```
This issue can happen because Train 1 can finish loading before Train 0 finishes loading and thus be selected since the dispacther thread only sees Train 1, not breaking the logic.
However, if both trains were to be in the queue, the logic will work correctly and westbound train will go before the eastbound train.

### Output
- `mst` correctly outputs the simulation to a file named `output.txt`.
- `mst` correctly overwrites `output.txt` if it already exitis.
- `mst` correctly uses the format string and prefixes the simulation time.
- `mst` correctly outputs the arrival of each train at it's departure point after loading.
- `mst` correctly outputs the crossing of each train.
- `mst` correctly outputs the arrival of each train at its destination.

## Sample Input
The sample input is stored in `input.txt` in my root file and has the expected output of
```
00:00:00.2 Train  5 is ready to go West
00:00:00.2 Train  5 is ON the main track going West
00:00:00.2 Train  7 is ready to go East
00:00:00.2 Train  6 is ready to go West
00:00:00.3 Train  4 is ready to go West
00:00:00.3 Train  5 is OFF the main track after going West
00:00:00.3 Train  4 is ON the main track going West
00:00:00.6 Train  0 is ready to go West
00:00:00.6 Train  4 is OFF the main track after going West
00:00:00.6 Train  7 is ON the main track going East
00:00:00.7 Train  1 is ready to go West
00:00:00.7 Train  2 is ready to go West
00:00:00.7 Train  7 is OFF the main track after going East
00:00:00.7 Train  0 is ON the main track going West
00:00:00.8 Train  3 is ready to go East
00:00:01.4 Train  0 is OFF the main track after going West
00:00:01.4 Train  3 is ON the main track going East
00:00:01.5 Train  3 is OFF the main track after going East
00:00:01.5 Train  1 is ON the main track going West
00:00:02.5 Train  1 is OFF the main track after going West
00:00:02.5 Train  2 is ON the main track going West
00:00:02.8 Train  2 is OFF the main track after going West
00:00:02.8 Train  6 is ON the main track going West
00:00:02.9 Train  6 is OFF the main track after going West
```
and total runtime of 2.9 seconds. Note that some of the prints within the same timestamp can appear in an arbitrary order.