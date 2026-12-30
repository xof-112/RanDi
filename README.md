# RanDi

English | [Deutsch](README.de.md)

![RanDi overview: one trigger in, up to eight out. Seven modes and the controls that shape the pattern.](docs/overview.png)

RanDi (short for Random Distributor) is a trigger distributor for the Expert Sleepers disting NT:
one trigger in, spread over 2 to 8 busses.
Version 0.1.1, loads on the disting NT, testing in progress. GPL-3.0.

**Built with AI:** the code, documentation and flyer were made with [Claude](https://claude.com) by Anthropic.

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

## Example: a wooden percussion set on D-9000

[D-9000](https://github.com/Radio32/D-9000-NT) is a drum plug-in with eight voices. Here the bass drum and the
closed and open hi-hat keep their own triggers. The other five voices, snare included, hold a wooden
percussion set, and RanDi plays all of it from one trigger on input 2.

With related sounds like these, RanDi works a bit like a multisample: the same trigger lands on a
different sample from hit to hit, so repeated hits sound less mechanical.

1. Add RanDi with **5 outputs** in a slot **above** D-9000.
2. Set RanDi's Trigger input to **input 2**. Its outputs are already on Aux 1 to 5.
3. In D-9000, set the Trigger input of the five percussion voices (TRIG IN: ROUTE bank, Shift +
   right pot). Bass drum and hi-hats stay on their defaults:

| D-9000 voice | Trigger input | Played by |
|---|---|---|
| BD | Input 1 (default) | its own trigger |
| CHH | Input 3 (default) | its own trigger |
| OHH | Input 4 (default) | its own trigger |
| SNR | Aux 1 | RanDi output 1 |
| CLP | Aux 2 | RanDi output 2 |
| P1 | Aux 3 | RanDi output 3 |
| P2 | Aux 4 | RanDi output 4 |
| CYM | Aux 5 | RanDi output 5 |

4. Load a wooden sound on each of the five voices: select the voice, push encoder R, pick a sound.
   The samples used here come from MusicRadar's SampleRadar:
   [213 free wooden percussion samples](https://www.musicradar.com/music-tech/samples/sampleradar-213-free-wooden-percussion-samples).
5. For varying hit strength, set CV velocity in D-9000 to **Gate V** and turn up Level vary in RanDi.

## Build

`make NT_API_PATH=/path/to/distingNT_API` with `arm-none-eabi-c++`.
Uses the disting NT API by Expert Sleepers (MIT, see API-LICENSE.txt).
