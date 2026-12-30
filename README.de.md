# RanDi

[English](README.md) | Deutsch

![RanDi-Übersicht (englisch)](docs/overview.png)

*Random Distributor: one trigger to 2-8 busses – disting NT plug-in*

RanDi steht für Random Distributor, ein Trigger-Verteiler für den Expert Sleepers disting NT: ein Trigger rein, verteilt auf 2 bis 8 Busse.
Version 0.1.1, lädt auf dem disting NT, Test läuft noch. GPL-3.0.

**Mit KI gebaut:** Code, Anleitung und Flyer sind mit [Claude](https://claude.com) von Anthropic entstanden.

## Installieren

`plugins/randi.o` auf der SD-Karte des NT nach `programs/plug-ins/` kopieren, NT neu starten.
Beim Hinzufügen fragt der NT nach **Outputs** (2 bis 8, Vorgabe 6).

## Einrichten

RanDi funktioniert mit jedem Algorithmus, der Trigger von einem Bus annimmt, und über die
Ausgangsbuchsen auch mit externen Modulen.

1. RanDi in einen Slot **über** dem Algorithmus setzen, der die Trigger bekommt. Der NT rechnet die
   Slots von oben nach unten.
2. **Trigger input** auf den Eingang mit dem Trigger stellen (Vorgabe: Eingang 3).
3. Jeden Output auf einen Bus legen. Vorgabe sind Aux 1, Aux 2 und so weiter; für externe Module die
   Ausgangsbuchsen wählen. Belegt ein anderer Algorithmus diese Busse, freie nehmen.
4. Im Ziel-Algorithmus dieselben Busse als Trigger-Eingänge einstellen.
5. Unbenutzte Outputs mit **Weight 0 %** herausnehmen, sonst gehen Schläge ins Leere.

Mehr oder weniger Outputs: am sichersten RanDi entfernen und mit der neuen Anzahl hinzufügen. Danach
Slot-Position und Routing neu einstellen.

## Parameter

### Distribute

| Parameter | Bereich | Wirkung |
|---|---|---|
| Mode | siehe unten | Verfahren |
| Repeat | 0-100 % | Chance, dass dasselbe Pad noch einmal kommt |
| Random | 0-100 % | Chance auf einen Sprung zu einem zufälligen Pad; geordnete Verfahren laufen von dort weiter |
| Max in a row | 1-16 | So oft darf ein Pad durch Repeat höchstens hintereinander kommen |
| Density | 0-100 % | Chance, dass ein Trigger überhaupt durchkommt |
| Double | 0-100 % | Chance, dass ein zweites Pad gleichzeitig schlägt |

| Mode | Reihenfolge |
|---|---|
| Forward | Round Robin: 1 2 3 4 5 6 1 ... |
| Reverse | 6 5 4 3 2 1 6 ... |
| Ping-pong | 1 2 3 4 5 6 5 4 ... |
| Shuffle | Jede Runde neu gemischt, jedes Pad einmal pro Runde (Vorgabe) |
| Walk | Zufällig ein Pad nach links oder rechts |
| Random | Frei gewürfelt nach Weights |
| Loop | Gewürfelte Folge, die sich wiederholt |

Steht Repeat auf 0, kommt außer im Loop nie zweimal dasselbe Pad hintereinander.

### Loop

Loop length: 1 bis 32 Trigger. Bei Random 0 % bleibt die Folge fest; darüber schreibt sie sich
Schritt für Schritt um. New loop von Off auf On würfelt eine neue Folge. Kurze Loops enthalten nicht
zwingend jedes Pad. Die Folge wird im Preset gespeichert.

### Weights

Gewicht je Pad für Random, Loop und die Zufallssprünge. **0 % nimmt das Pad in jedem Verfahren heraus.**

### Gates

Gate length 1-200 ms, 0 = so lang wie der Eingangstrigger. Level 1,5-10 V. Level vary senkt den Pegel
pro Schlag zufällig ab, nie unter 1,5 V.

### Routing

Trigger input, Reset input (Folge beginnt von vorn, z. B. am Taktanfang), je Output Bus und Add/Replace.

## Display

Oben die Pads (gedimmt = Weight 0), unten die letzten 32 Trigger, eine Zeile pro Pad.

## Beispiel: Wooden Percussion Set auf D-9000

[D-9000](https://github.com/Radio32/D-9000-NT) ist ein Drum-Plug-in mit acht Stimmen. Hier behalten Bassdrum,
Closed und Open Hi-Hat ihre eigenen Trigger. Auf den anderen fünf Stimmen, auch der Snare, liegt ein
Wooden Percussion Set, und RanDi spielt es komplett mit einem einzigen Trigger an Eingang 2.

Mit verwandten Sounds wie diesen wirkt RanDi ein bisschen wie ein Multisample: Derselbe Trigger
trifft von Schlag zu Schlag ein anderes Sample, Wiederholungen klingen dadurch weniger mechanisch.

1. RanDi mit **5 Outputs** in einen Slot **über** D-9000 setzen.
2. In RanDi den Trigger input auf **Eingang 2** stellen. Die Outputs liegen schon auf Aux 1 bis 5.
3. In D-9000 den Trigger input der fünf Percussion-Stimmen umstellen (TRIG IN: ROUTE-Bank, Shift +
   Poti rechts). Bassdrum und Hi-Hats bleiben auf der Vorgabe:

| D-9000-Stimme | Trigger input | gespielt von |
|---|---|---|
| BD | Eingang 1 (Vorgabe) | eigenem Trigger |
| CHH | Eingang 3 (Vorgabe) | eigenem Trigger |
| OHH | Eingang 4 (Vorgabe) | eigenem Trigger |
| SNR | Aux 1 | RanDi Output 1 |
| CLP | Aux 2 | RanDi Output 2 |
| P1 | Aux 3 | RanDi Output 3 |
| P2 | Aux 4 | RanDi Output 4 |
| CYM | Aux 5 | RanDi Output 5 |

4. Auf jede der fünf Stimmen einen Holz-Sound laden: Stimme wählen, Encoder R drücken, Sound aussuchen.
   Die Samples dafür stammen von SampleRadar (MusicRadar):
   [213 free wooden percussion samples](https://www.musicradar.com/music-tech/samples/sampleradar-213-free-wooden-percussion-samples).
5. Für wechselnde Anschlagstärke: in D-9000 CV velocity auf **Gate V**, in RanDi Level vary aufdrehen.

## Bauen

`make NT_API_PATH=/pfad/zu/distingNT_API` mit `arm-none-eabi-c++`.
Benutzt die disting NT API von Expert Sleepers (MIT, siehe API-LICENSE.txt).
