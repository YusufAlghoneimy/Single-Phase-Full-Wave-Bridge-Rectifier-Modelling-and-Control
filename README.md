<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="assets/hero-dark.svg"><img src="assets/hero.svg" alt="One half cycle of the supply with the firing angle stepping through 30, 60, 90 and 120 degrees" width="100%"></picture></p>

| Supply | Load | Firing angle | Timer step | Switches |
|:-:|:-:|:-:|:-:|:-:|
| 7.2 V rms, 50 Hz | 33 Ω | 0 to 150° | 0.5 µs | 4 × BT151 |

A single phase, fully controlled bridge rectifier. An Arduino Uno detects each zero crossing of the supply, waits for the delay that matches the requested angle and fires the right pair of thyristors. A later firing point means a lower DC voltage. The angle is sent over the serial port and applies from the next half cycle.

The converter was calculated, simulated in Proteus with the compiled firmware, laid out as an Arduino shield in KiCad and measured on the bench.

## Bench results

<table>
<tr>
<td width="33%"><img src="hardware/oscilloscope_alpha_30.jpg" alt="Oscilloscope at 30 degrees"><br><b>30°</b></td>
<td width="33%"><img src="hardware/oscilloscope_alpha_60.jpg" alt="Oscilloscope at 60 degrees"><br><b>60°</b></td>
<td width="33%"><img src="hardware/oscilloscope_alpha_90.jpg" alt="Oscilloscope at 90 degrees"><br><b>90°</b></td>
</tr>
</table>

Cyan is VO+ and yellow is VO−, both measured from −AC at 5 V and 5 ms per division. The load voltage is CH1 − CH2. The red trace is the scope's sum, CH1 + CH2.

## Circuit

<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="assets/bridge-dark.svg"><img src="assets/bridge.svg" alt="Arduino on the 5 V side, SCR bridge on the AC side and five optocouplers across the isolation gap" width="100%"></picture></p>

T1 and T3 conduct in the positive half cycle, T2 and T4 in the negative one. The only link between the two sides is light: four MOC3021 gate drivers and one PC817 for the zero crossing signal. The drawing shows one gate connection of the four.

**KiCad schematic** ([PDF](kicad/images/kicad_schematic.pdf))

<img src="kicad/images/kicad_schematic.png" alt="KiCad schematic, revision 3.0" width="100%">

**Proteus schematic**

<img src="https://github.com/user-attachments/assets/80057ce1-e348-4d55-8839-6627b0ee328a" alt="Proteus schematic" width="100%">

<details>
<summary>Component values and pin map</summary>

| Part | Value | Reason |
|:--|:--|:--|
| Q1 to Q4 | BT151 | 12 A, 500 V, gate trigger current up to 15 mA |
| U1 to U4 | MOC3021 | one isolated gate driver per SCR |
| U5 | PC817 | isolated zero crossing signal |
| R13, R14 | 330 Ω | about 11.5 mA peak in the PC817 LED, limit 50 mA |
| D1 to D4 | 1N4007 | rectifier for the detector input |
| R15 | 10 kΩ | pull up, HIGH at the zero crossing |
| R9 to R12 | 150 Ω | about 26 mA in each MOC3021 LED, 15 mA needed |
| R5 to R8, D5 to D8 | 47 Ω, 1N4148 | gate current limit and reverse blocking |
| R1 to R4 | 1 kΩ | hold the gates low against noise |
| Load | 33 Ω, 5 W | 1.57 W worst case at 0° |

| Pin | Signal |
|:-:|:--|
| D2 | zero crossing pulse |
| D8, D9, D10, D11 | gates of T1, T4, T3, T2 |
| D13 | LED, on while the supply is detected |

</details>

## Output voltage

```math
V_{dc} = \frac{V_m}{\pi}(1+\cos\alpha) \qquad V_{rms} = V_m\sqrt{\frac{\pi-\alpha+\tfrac{1}{2}\sin 2\alpha}{2\pi}} \qquad V_m = 10.18\ \text{V}
```

<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="assets/angles-dark.svg"><img src="assets/angles.svg" alt="Ideal load voltage at 30, 60, 90 and 120 degrees" width="100%"></picture></p>

Hand derivation: [`hand_analysis.jpg`](docs/hand_analysis.jpg)

## Theory and simulation

<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="assets/theory-vs-proteus-dark.svg"><img src="assets/theory-vs-proteus.svg" alt="Theory curve with the four Proteus readings below it" width="92%"></picture></p>

| α | Theory | Proteus | Error |
|:-:|--:|--:|--:|
| 30° | 6.05 V | 4.21 V | 30.4 % |
| 60° | 4.86 V | 3.94 V | 19.0 % |
| 90° | 3.24 V | 2.65 V | 18.2 % |
| 120° | 1.62 V | 1.15 V | 29.0 % |

The theory assumes ideal switches. Two SCRs in series drop about 1 V each, which is a large share of a 10.18 V peak. The error at 30° is the largest because a BT151 only stays on above its latching current, and at 7.2 V that happens at roughly 33 to 50°. The delays calculated by the firmware match the theory to within 2 µs, so timing is not the cause.

<table>
<tr>
<td width="50%"><img src="proteus/images/simulation_alpha_30.png" alt="Proteus at 30 degrees"><br>30°</td>
<td width="50%"><img src="proteus/images/simulation_alpha_60.png" alt="Proteus at 60 degrees"><br>60°</td>
</tr>
<tr>
<td><img src="proteus/images/simulation_alpha_90.png" alt="Proteus at 90 degrees"><br>90°</td>
<td><img src="proteus/images/simulation_alpha_120.png" alt="Proteus at 120 degrees"><br>120°</td>
</tr>
</table>

Yellow: AC supply. Blue: gate signal. Pink: positive load terminal.

<details>
<summary>Voltmeter readings</summary>
<br>

The output passes through a 10 kΩ and 2.2 µF filter, because a DC voltmeter does not settle on a pulsed voltage.

<img src="proteus/images/voltmeter_alpha_30.png" alt="4.21 V at 30 degrees" width="24%"> <img src="proteus/images/voltmeter_alpha_60.png" alt="3.94 V at 60 degrees" width="24%"> <img src="proteus/images/voltmeter_alpha_90.png" alt="2.65 V at 90 degrees" width="24%"> <img src="proteus/images/voltmeter_alpha_120.png" alt="1.15 V at 120 degrees" width="24%">
</details>

## Firmware

[`ENEE502_firing_v5.ino`](firmware/ENEE502_firing_v5/ENEE502_firing_v5.ino), all timing in interrupts.

```text
D2 edge  ->  zcdISR()            measure the pulse, take its middle as the true zero
                                 update the half cycle length (smoothed over about 8)
                                 schedule the firing point
Timer1 A ->  TIMER1_COMPA_vect   gates on, single port write
Timer1 B ->  TIMER1_COMPB_vect   gates off at 140 degrees
loop()   ->  serial input, 25 ms loss of signal check, all gates off if it trips
```

The gates stay on from the firing angle until 140°. An SCR that does not latch at first gets another chance as the voltage rises, and the pulse still ends well before the next zero crossing.

## PCB

Arduino Uno shield. The ground plane stops at the optocouplers, and no copper crosses the gap between the two sides.

<table>
  <tr>
    <td width="50%" align="center">
      <img src="kicad/images/Screenshot_2.png" alt="Shield in the KiCad PCB editor"><br>
      KiCad layout
    </td>
    <td width="50%" align="center">
      <img src="kicad/images/Screenshot_3.png" alt="Shield in the KiCad PCB editor"><br>
      PCB
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="kicad/images/pcb_top.png" alt="Top copper"><br>
      Top copper
    </td>
    <td width="50%" align="center">
      <img src="kicad/images/pcb_bottom.png" alt="Bottom copper"><br>
      Bottom copper, seen from below
    </td>
  </tr>
</table>


Header J3 carries +AC, −AC, VO+ and VO−. J4 carries the zero crossing pulse, one gate signal and ground, for probing.

<details>
<summary>More board views</summary>
<br>
<img src="kicad/images/pcb_both_layers.png" alt="Both copper layers" width="49%"> <img src="kicad/images/pcb_kicad_editor.png" alt="Board in KiCad with zero unrouted connections" width="49%">
</details>

## Setup

> [!WARNING]
> Designed and tested at 7.2 V rms from a laboratory source. Do not connect it to the mains.

**Hardware.** Upload the sketch to an Uno, fit the shield, connect the load to J2 and the supply to J1. Open the Serial Monitor at 9600 baud with a newline ending and send an angle from 0 to 150, or `?` for the status. Clip both scope grounds to −AC.

**Proteus 8.** Install an Arduino Uno R3 library (the project uses the ElectronicsTree one), open [`PowerElectronics.pdsprj`](proteus/PowerElectronics.pdsprj) and keep the folder structure, because the firmware is linked by a relative path. If the thyristor model is not found, point `SPICEFILE` of U1 to U4 to [`BT151.LIB`](proteus/BT151.LIB).

**Board.** [KiCad 10 project](kicad/ENEE502_shield.kicad_pro), [Gerber files](kicad/gerbers), [parts list](kicad/ENEE502_shield_BOM.csv).

## Known limits

- The 7.2 V supply makes the SCR drops and the latching limit dominant.
- The average output was not measured with a DC meter on the bench. The hardware was checked by waveform.
- Resistive load only.
- Open loop. The angle is set by hand.

## Report and credits

[Project report, 29 pages](docs/SCR_Bridge_Report.pdf)

Yusuf Osama Alghoneimy (project lead), Yahia Amr, Ziad Bahaa, Omar Khashaba, Ahmed Asser. Supervised by Dr. Noha Shouman and Dr. Abdullah Amin. ENEE502 Power Electronics I, German International University, 2026.

Firmware, SPICE model, Proteus and KiCad files under [MIT](LICENSE). Report, figures and photos under [CC BY 4.0](LICENSE-CC-BY-4.0.md).
