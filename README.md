# Train Management System (Multi-Thread Scheduling)
##### CSC 360 (Operating Systems) Programming Assignment

## Overview
A simple multi-thread scheduling system creating using the C and a focus on the POSIX `pthread` library to simulate an automated control system the railway track shown in **Figure 1**.
![Figure 1](figures/figure1.png)

## Useage
Use the included `Makefile` to compile `mts.c`. `mts` accepts only one line parameter which is the name of the input file containing the definitions of the trains. `mts` will then output a text file named `output.txt` containing a list of timestamped events of when trains finish loading, start crossing and finish crossing the railway. If there is an existing `output.txt` it is overwritten.

### Input file format
The input files have a simple format. Each line contains the information about a single train, such that:

- The first field specifies the direction of the train. It is one of the following four characters: `e`, `E`, `w`, or `W`
    - `e` or `E` specifies a train headed East (East-Bound): `e` represents an east-bound low-priority train, and `E` represents an east-bound high-priority train;
    - `w` or `W` specifies a train headed West (West-Bound): `w` represents a west-bound low-priority train, and `W` represents a west-bound high-priority train.
- Immediately following (separated by a space) is an integer that indicates the loading time of the train.
- Immediately following (separated by a space) is an integer that indicates the crossing time of the train.
- A newline (`\n`) ends the line.

For a sample input and expected output, refer to [Sample Input](#sample-input).

## Features

### Trains
Each train, which will be simulated by a thread, has the following attributes:
1. `Number`: An integer uniquely identifying each train, starting from 0.
2. `Direction`:
    - If the direction of a train is Westbound, it starts from the East station and travels to the West station.
    - If the direction of a train is Eastbound, it starts from the West station and travels to the East station.
3. `Priority`: The priority of the station from which it departs.
4. `Loading Time`: The amount of time that it takes to load it before it is ready to depart.
5. `Crossing Time`: The amount of time that the train takes to cross the main track.

Loading time and crossing time are measured in 10ths of a second. These durations are be simulated by having the threads, which represent trains, `usleep()` for the required amount of time.

Trains are numbered sequentially from 0 according to their order in the input file.

### Simulation rules
The rules enforced by the automated control system are:
- Only one train is on the main track at any given time.
- Only loaded trains can cross the main track.
- If there are multiple loaded trains, the one with the high priority crosses.
- If two loaded trains have the same priority, then:
    - If they are both traveling in the same direction, the train which finished loading first gets the clearance to cross first. If they finished loading at the same time, the one that appeared first in the input file gets the clearance to cross first.
    - If they are traveling in opposite directions, pick the train which will travel in the direction opposite of which the last train to cross the main track traveled. If no trains have crossed the main track yet, the Westbound train has the priority.
- To avoid starvation, if there are two trains in the same direction traveling through the main track back to back, the trains waiting in the opposite direction get a chance to dispatch one train if any.

## Sample Input
Below is a sample input which can also be found in `input.txt`.
``` bash
W 6 7
W 7 10
W 7 3
E 8 1
W 3 3
w 2 1
w 2 1
e 2 1
```
It has the expected output of
```bash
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
and a total runtime of 2.9 seconds.
