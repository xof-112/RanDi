# RanDi

[Deutsch](README.md) | English

RanDi (short for Random Distributor) is a trigger distributor for the Expert Sleepers disting NT:
one trigger in, spread over 2 to 8 busses.
Version 0.1.1, loads on the disting NT, testing in progress. GPL-3.0.

## Install

Copy `plugins/randi.o` to `programs/plug-ins/` on the NT's SD card and restart the NT.
When you add the algorithm, the NT asks for the number of **Outputs** (2 to 8, default 6).

## Setup

RanDi works with any algorithm that takes triggers from a bus, and with external modules through the
output jacks.

1. Put RanDi in a slot **above** the algorithm that receives the triggers. The NT processes slots from
   top to bottom.
2. Set **Trigger input** to the input that carries your trigger (default: input 3).
3. Give each output a bus. The defaults are Aux 1, Aux 2 and so on; for external modules, choose the
   output jacks. If another algorithm uses these busses, pick free ones.
4. In the receiving algorithm, set the same busses as trigger inputs.
5. Take unused outputs out with **Weight 0 %**, or some hits will go nowhere.

To change the number of outputs, the safest way is to remove RanDi and add it again with the new
number. Then set its slot position and routing again.

## Parameters

### Distribute

| Parameter | Range | What it does |
|---|---|---|
| Mode | see below | How pads are chosen |
| Repeat | 0-100 % | Chance that the same pad plays again |
| Random | 0-100 % | Chance of a jump to a random pad; ordered modes carry on from there |
| Max in a row | 1-16 | The most times Repeat may play one pad in a row |
| Density | 0-100 % | Chance that a trigger gets through at all |
| Double | 0-100 % | Chance that a second pad plays at the same time |

| Mode | Order |
|---|---|
| Forward | Round robin: 1 2 3 4 5 6 1 ... |
| Reverse | 6 5 4 3 2 1 6 ... |
| Ping-pong | 1 2 3 4 5 6 5 4 ... |
| Shuffle | Reshuffled every round, each pad once per round (default) |
| Walk | One pad to the left or right, at random |
| Random | Free choice, following Weights |
| Loop | A random sequence that repeats |

With Repeat at 0, no pad plays twice in a row, except in Loop mode or when only one pad is enabled.

### Loop

Loop length is 1 to 32 triggers. With Random at 0 % the sequence stays as it is; above that, it
rewrites itself step by step. Switching New loop from Off to On makes a new sequence. Short loops
don't necessarily include every pad. The sequence is saved in the preset.

### Weights

Each pad's weight for Random, Loop and random jumps. **0 % takes the pad out in every mode.**

### Gates

Gate length is 1 to 200 ms; 0 follows the length of the input trigger. Level is 1.5 to 10 V.
Level vary randomly lowers the level of each hit, never below 1.5 V.

### Routing

Trigger input, Reset input (restarts the sequence, for example at the start of a bar), and a bus and
Add/Replace mode for each output.

## Display

The pads are at the top (dimmed = weight 0), the last 32 triggers below, one row per pad.

## Example: drums with D-9000

[D-9000](https://github.com/Radio32/D-9000-NT) is a drum plug-in with eight voices. Here the bass drum and snare
are on inputs 1 and 2, and RanDi spreads the trigger on input 3 over the other six drums.

1. Add RanDi with 6 outputs in a slot **above** D-9000.
2. RanDi's Trigger input defaults to input 3 and its outputs to Aux 1 to 6, so nothing needs changing.
3. In D-9000, set each drum's Trigger input (TRIG IN: ROUTE bank, Shift + right pot):

| D-9000 drum | Trigger input | From RanDi |
|---|---|---|
| BD | Input 1 | - |
| SNR | Input 2 | - |
| CHH | Aux 1 | Output 1 |
| OHH | Aux 2 | Output 2 |
| CLP | Aux 3 | Output 3 |
| P1 | Aux 4 | Output 4 |
| P2 | Aux 5 | Output 5 |
| CYM | Aux 6 | Output 6 |

4. Set **Choke to Off** on CHH and OHH. By default both are in group A and cut each other off, which
   you don't want with percussion sounds.
5. Load your samples: select a drum, push encoder R, pick a sound.
6. For varying hit strength, set CV velocity in D-9000 to **Gate V** and turn up Level vary in RanDi.

## Build

`make NT_API_PATH=/path/to/distingNT_API` with `arm-none-eabi-c++`.
Uses the disting NT API by Expert Sleepers (MIT, see API-LICENSE.txt).
