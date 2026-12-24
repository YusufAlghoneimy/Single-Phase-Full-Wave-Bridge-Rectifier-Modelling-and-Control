<p align="center">
  <img src="assets/banner.png" alt="Single phase SCR bridge rectifier: AC supply, gate drive and load voltage at a firing angle of 60 degrees" width="100%">
</p>

<p align="center">
  <a href="docs/SCR_Bridge_Report.pdf"><b>Project report (29 pages)</b></a> &nbsp;·&nbsp;
  <a href="#quick-start"><b>Quick start</b></a> &nbsp;·&nbsp;
  <a href="#the-firmware"><b>Firmware</b></a> &nbsp;·&nbsp;
  <a href="#results"><b>Results</b></a> &nbsp;·&nbsp;
  <a href="#repository-map"><b>Repository map</b></a>
</p>

<br>

A diode bridge gives one fixed DC voltage. Replace the diodes with thyristors (SCRs) and the output becomes adjustable: each SCR waits until it is told to conduct, and the later it is fired in the half cycle, the less voltage reaches the load. The hard part is timing. The controller has to find every zero crossing of the supply, wait exactly the right delay and fire the gates, 100 times a second, without ever touching the AC side electrically.

This repository is the complete record of that converter: the hand analysis, a Proteus simulation that runs the real compiled firmware, an Arduino Uno shield designed in KiCad, the interrupt driven firing code, and oscilloscope captures from the working hardware. Type an angle on the laptop and the output changes from the next half cycle.

<p align="center">
  <img src="assets/metrics.png" alt="0 to 150 degree firing angle control, 0.5 microsecond timer resolution, less than 2 microseconds calculated delay error, 5 optocouplers, 25 ms loss of signal cut off" width="100%">
</p>

## Contents

| | Section | What it covers |
|:-:|:--|:--|
| 1 | [How it works](#how-it-works) | From the zero crossing to the load voltage |
| 2 | [Theory](#theory) | Average and RMS output against the firing angle |
| 3 | [The circuit](#the-circuit) | Detector, gate drivers, bridge and component choices |
| 4 | [The PCB](#the-pcb) | Arduino Uno shield with an isolation gap |
| 5 | [The firmware](#the-firmware) | Zero crossing interrupt, Timer1 firing, serial control |
| 6 | [Results](#results) | Proteus, theory against simulation, oscilloscope |
| 7 | [Quick start](#quick-start) | Run the simulation, flash the board, order the PCB |

<br>

## How it works

<p align="center"><img src="assets/block_diagram.png" alt="Block diagram: AC supply, SCR bridge, load, zero crossing detector, Arduino Uno and gate drivers" width="85%"></p>

1. **Detect.** A small diode bridge and a PC817 optocoupler turn every zero crossing of the supply into a short HIGH pulse on pin D2.
2. **Wait.** Timer1 on the Arduino counts the delay that matches the firing angle α. One half cycle at 50 Hz lasts 10 ms, so the delay is **t = (α / 180°) × 10 ms**.
3. **Fire.** Four MOC3021 opto triacs switch on the gates. Only the forward biased pair can conduct: T1 and T3 in the positive half cycle, T2 and T4 in the negative one.
4. **Turn off.** With a resistive load the current falls to zero at the end of the half cycle and the pair switches off by itself.

| Firing angle α | Delay after the zero crossing | Gate pulse (α to 140°) |
|:-:|:-:|:-:|
| 0° | 0 ms | 7.78 ms |
| 30° | 1.667 ms | 6.11 ms |
| 60° | 3.333 ms | 4.44 ms |
| 90° | 5.000 ms | 2.78 ms |
| 120° | 6.667 ms | 1.11 ms |

## Theory

For a 7.2 V rms supply (peak 10.18 V) and a 33 Ω load, the ideal output of the bridge is:

```math
V_{dc} = \frac{V_m}{\pi}(1+\cos\alpha) \qquad\qquad V_{rms} = V_m\sqrt{\frac{\pi-\alpha+\tfrac{1}{2}\sin 2\alpha}{2\pi}}
```

<p align="center"><img src="assets/theory_waveforms.png" alt="Ideal load voltage at firing angles of 30, 60, 90 and 120 degrees" width="100%"></p>
<p align="center"><sub>Ideal load voltage. The grey curve is the rectified supply; the red area is the part that reaches the load.</sub></p>

| α | V<sub>dc</sub> | I<sub>dc</sub> | V<sub>rms</sub> | I<sub>rms</sub> |
|:-:|:-:|:-:|:-:|:-:|
| 0° | 6.48 V | 196 mA | 7.20 V | 218 mA |
| 30° | 6.05 V | 183 mA | 7.10 V | 215 mA |
| 60° | 4.86 V | 147 mA | 6.46 V | 196 mA |
| 90° | 3.24 V | 98 mA | 5.09 V | 154 mA |
| 120° | 1.62 V | 49 mA | 3.18 V | 96 mA |

At 90° the average is exactly half of its value at 0°, while the RMS value falls more slowly. The original derivation is in [`docs/hand_analysis.jpg`](docs/hand_analysis.jpg).

## Kicad & Proteus model circuits

<p align="center"><img src="kicad/images/kicad_schematic.png" alt="KiCad schematic: full wave rectifier, zero crossing circuit and Arduino Uno" width="100%"></p>
<p align="center"><sub>KiCad schematic, revision 3.0. FWR is the SCR bridge, ZCR the zero crossing circuit and µC the Arduino. A vector version is in <a href="kicad/images/kicad_schematic.pdf"><code>kicad_schematic.pdf</code></a>.</sub></p>
<img width="1616" height="896" alt="image" src="https://github.com/user-attachments/assets/80057ce1-e348-4d55-8839-6627b0ee328a" />

| Part | Value | Why |
|:--|:--|:--|
| Q1 to Q4 | BT151 | 12 A, 500 V SCR with a gate trigger current up to 15 mA |
| U1 to U4 | MOC3021 | Opto triac gate drivers, one per SCR |
| U5 | PC817 | Carries the zero crossing signal to the Arduino by light |
| R13, R14 | 330 Ω | Hold the PC817 LED at about 11.5 mA peak, below its 50 mA limit |
| D1 to D4 | 1N4007 | Rectify the detector input so it works in both half cycles |
| R15 | 10 kΩ | Pull up that makes the pulse HIGH at the zero crossing |
| R9 to R12 | 150 Ω | About 26 mA in each MOC3021 LED, above the 15 mA it needs |
| R5 to R8, D5 to D8 | 47 Ω, 1N4148 | Limit the gate current and block reverse current |
| R1 to R4 | 1 kΩ | Hold the gates low so noise cannot fire an SCR |
| Load | 33 Ω, 5 W | Worst case 1.57 W at α = 0° |

**Two isolated halves.** The five optocouplers are the only link between the 5 V Arduino side and the AC side. −AC is never connected to the Arduino ground.

| Arduino pin | Connected to |
|:-:|:--|
| D2 | Zero crossing pulse from the PC817 |
| D8, D9, D10, D11 | Gate drivers of T1, T4, T3 and T2 |
| D13 | On board LED, lit while the zero crossing signal is present |

## The PCB

The shield plugs straight onto an Arduino Uno. The logic side sits on the left, the AC side on the right, and no copper crosses the gap between them.

<table>
<tr>
<td width="50%"><img src="kicad/images/Screenshot_2.png" alt="3D render of the shield"></td>
<td width="50%"><img src="kicad/images/pcb_both_layers.png" alt="Both copper layers of the shield"></td>
</tr>
<tr>
<td valign="top"><sub><b>PCB Schematic view.</b> The four TO-220 SCRs stand beside the supply and load terminals.</sub></td>
<td valign="top"><sub><b>Both copper layers.</b> The ground plane stops at the optocouplers, which straddle the isolation gap.</sub></td>
</tr>
</table>

<details>
<summary><b>More board views:</b> top copper, bottom copper, KiCad editor</summary>
<br>
<table>
<tr>
<td width="50%"><img src="kicad/images/pcb_top.png" alt="Top copper and silkscreen"></td>
<td width="50%"><img src="kicad/images/pcb_bottom.png" alt="Bottom copper"></td>
</tr>
<tr>
<td><sub>Top copper and silkscreen</sub></td>
<td><sub>Bottom copper, seen from below</sub></td>
</tr>
</table>
<p align="center"><img src="kicad/images/pcb_kicad_editor.png" alt="Board open in the KiCad PCB editor with zero unrouted connections" width="90%"></p>
</details>

Header **J3** brings out +AC, −AC, VO+ and VO−, and **J4** brings out the zero crossing pulse, one gate signal and ground, so every waveform can be probed without clipping onto components. Parts list: [`ENEE502_shield_BOM.csv`](kicad/ENEE502_shield_BOM.csv).

## The firmware

[`ENEE502_firing_v5.ino`](firmware/ENEE502_firing_v5/ENEE502_firing_v5.ino) does all of its timing in interrupts, so printing or typing on the serial port never disturbs the firing.

| Block | What it does |
|:--|:--|
| `zcdISR()` | Runs on both edges of the zero crossing pulse, measures its width and schedules the next firing instant |
| `TIMER1_COMPA_vect` | Switches all four gate drivers on with a single port write |
| `TIMER1_COMPB_vect` | Ends the gate pulse |
| `applyAlpha()` | Converts the angle into timer ticks using the measured half cycle |
| `loop()` | Reads new angles from the serial port and watches for loss of signal |

Four details make it reliable:

- **It finds the true zero.** The detector pulse starts just before the zero crossing and ends just after it. The code measures the pulse and uses its middle as the reference.
- **It follows the supply frequency.** The half cycle is measured and smoothed over about 8 half cycles, so the angle stays correct if the source is not exactly 50 Hz.
- **It keeps trying.** The gate stays on from α until 140°. If an SCR does not latch at first, it gets another chance as the voltage rises, and the pulse always ends well before the next zero crossing.
- **It fails safe.** If no zero crossing arrives for 25 ms, all gates switch off until the signal returns.

```text
ENEE502 SCR firing controller v5
alpha = 30.0 deg  (fires 1.667 ms after each zero crossing)
  note: at 7.2 V the SCRs fire at ~33-50 deg minimum
Type a new angle and press Enter (0-150 deg), ? for status
90
alpha = 90.0 deg  (fires 5.000 ms after each zero crossing)
```

## Results

### Proteus simulation

The simulation runs the same compiled firmware as the board. On the virtual scope, yellow is the AC supply, blue the gate signal and pink the positive load terminal.

<table>
<tr>
<td width="50%"><img src="proteus/images/simulation_alpha_30.png" alt="Proteus simulation at 30 degrees"></td>
<td width="50%"><img src="proteus/images/simulation_alpha_60.png" alt="Proteus simulation at 60 degrees"></td>
</tr>
<tr>
<td align="center"><sub><b>α = 30°</b></sub></td>
<td align="center"><sub><b>α = 60°</b></sub></td>
</tr>
<tr>
<td><img src="proteus/images/simulation_alpha_90.png" alt="Proteus simulation at 90 degrees"></td>
<td><img src="proteus/images/simulation_alpha_120.png" alt="Proteus simulation at 120 degrees"></td>
</tr>
<tr>
<td align="center"><sub><b>α = 90°</b></sub></td>
<td align="center"><sub><b>α = 120°</b></sub></td>
</tr>
</table>

<details>
<summary><b>Full Proteus schematic and voltmeter readings</b></summary>
<br>
<p align="center"><img src="proteus/images/proteus_schematic.png" alt="Complete Proteus schematic" width="95%"></p>

A DC voltmeter does not settle on a pulsed voltage, so the output is averaged by a 10 kΩ and 2.2 µF filter first.

<table>
<tr>
<td width="25%"><img src="proteus/images/voltmeter_alpha_30.png" alt="4.21 V at 30 degrees"></td>
<td width="25%"><img src="proteus/images/voltmeter_alpha_60.png" alt="3.94 V at 60 degrees"></td>
<td width="25%"><img src="proteus/images/voltmeter_alpha_90.png" alt="2.65 V at 90 degrees"></td>
<td width="25%"><img src="proteus/images/voltmeter_alpha_120.png" alt="1.15 V at 120 degrees"></td>
</tr>
<tr>
<td align="center"><sub><b>30°</b>: 4.21 V</sub></td>
<td align="center"><sub><b>60°</b>: 3.94 V</sub></td>
<td align="center"><sub><b>90°</b>: 2.65 V</sub></td>
<td align="center"><sub><b>120°</b>: 1.15 V</sub></td>
</tr>
</table>
</details>

### Theory against simulation

<p align="center"><img src="assets/theory_vs_simulation.png" alt="Average output voltage against firing angle, theory curve and Proteus points" width="78%"></p>

| α | Theory | Proteus | Difference | Error |
|:-:|:-:|:-:|:-:|:-:|
| 30° | 6.05 V | 4.21 V | 1.84 V | 30.4 % |
| 60° | 4.86 V | 3.94 V | 0.92 V | 19.0 % |
| 90° | 3.24 V | 2.65 V | 0.59 V | 18.2 % |
| 120° | 1.62 V | 1.15 V | 0.47 V | 29.0 % |

The simulation follows the shape of the theory but sits lower, and the reasons are physical:

- **SCR voltage drop.** Two SCRs conduct in series and each drops about 1 V. Out of a 10.18 V peak, that is a large share. The theory assumes ideal switches.
- **Minimum firing angle.** An SCR only stays on once its latching current flows. At 7.2 V that happens at roughly 33 to 50°, so a 30° command actually fires later. This is why the largest error is at 30°.
- **Ripple.** The filter time constant is only about two ripple periods, so the voltmeter reading still moves slightly.

Timing is not the cause: the delays calculated by the firmware match theory to within 2 µs.

### On the bench

<table>
<tr>
<td width="33%"><img src="hardware/oscilloscope_alpha_30.jpg" alt="Oscilloscope at 30 degrees"></td>
<td width="33%"><img src="hardware/oscilloscope_alpha_60.jpg" alt="Oscilloscope at 60 degrees"></td>
<td width="33%"><img src="hardware/oscilloscope_alpha_90.jpg" alt="Oscilloscope at 90 degrees"></td>
</tr>
<tr>
<td align="center"><sub><b>α = 30°</b></sub></td>
<td align="center"><sub><b>α = 60°</b></sub></td>
<td align="center"><sub><b>α = 90°</b></sub></td>
</tr>
</table>

Cyan is VO+ and yellow is VO−, both measured from −AC at 5 V and 5 ms per division. The red trace is the scope's CH1 + CH2; the true load voltage is CH1 − CH2. As α increases, conduction starts later in each half cycle, and at 90° the output jumps close to the supply peak and follows the falling half of the sine wave, as in the simulation.

## Quick start

> [!WARNING]
> This converter was designed and tested at **7.2 V rms** from a low voltage laboratory source. Do not connect it to the mains.

**Run the simulation (Proteus 8)**

1. Install an Arduino Uno R3 library for Proteus. The project uses the one from ElectronicsTree.
2. Open [`proteus/PowerElectronics.pdsprj`](proteus/PowerElectronics.pdsprj). Keep the folder structure as it is, because the project finds the firmware through a relative path.
3. The SCRs appear as 2N5064 symbols but run our own BT151 model. If Proteus cannot find it, edit U1 to U4 and point `SPICEFILE` to [`BT151.LIB`](proteus/BT151.LIB) on your computer.
4. Press play and type an angle in the Virtual Terminal.

**Run the hardware**

1. Open the [sketch](firmware/ENEE502_firing_v5/ENEE502_firing_v5.ino) in the Arduino IDE and upload it to an Uno. No extra libraries are needed.
2. Fit the shield, connect the 33 Ω load to J2 and the AC supply to J1.
3. Open the Serial Monitor at **9600 baud** with a newline ending. Type an angle from 0 to 150, or `?` for the status and the measured supply frequency.
4. To probe the output, put both scope ground clips on −AC and read VO+ and VO− on two channels.

**Make the board**

Open [`kicad/ENEE502_shield.kicad_pro`](kicad/ENEE502_shield.kicad_pro) in KiCad 10, or zip the [`gerbers`](kicad/gerbers) folder and send it to a PCB manufacturer.

## Repository map

```
Single-Phase-Full-Wave-Bridge-Rectifier-Modelling-and-Control
├── firmware
│   ├── ENEE502_firing_v5       Arduino sketch
│   └── ENEE502_firing_v5.hex   compiled firmware
├── proteus
│   ├── PowerElectronics.pdsprj Proteus 8 project
│   ├── BT151.LIB               SPICE model of the BT151 thyristor
│   ├── PowerElectronics Project/Hex   firmware used by the simulation
│   └── images                  schematic, waveforms and voltmeter readings
├── kicad
│   ├── ENEE502_shield.*        schematic, board and project files
│   ├── 3dmodels                component models used by the board
│   ├── gerbers                 manufacturing files
│   └── images                  schematic, copper layers and 3D view
├── hardware                    oscilloscope captures from the real circuit
├── docs                        project report and hand analysis
└── assets                      figures used in this README
```

## Limitations and next steps

- **Low supply voltage.** At 7.2 V the SCR drops and the latching limit dominate. A higher isolated supply would bring the output closer to theory and allow smaller firing angles.
- **Hardware average not measured.** The bench results are judged from the waveforms. A true DC reading at each angle would complete the comparison.
- **Resistive load only.** An inductive load would keep the SCRs conducting past the zero crossing and needs its own analysis.
- **Open loop.** The angle is set by hand. Measuring the output through an isolated channel would allow closed loop voltage control.

## Team

**Yusuf Osama Alghoneimy** (project lead) · **Yahia Amr** · **Ziad Bahaa** · **Omar Khashaba** · **Ahmed Asser**

**Supervision.** Dr. Noha Shouman (course instructor) and Dr. Abdullah Amin (teaching assistant).

Built for ENEE502 Power Electronics I, German International University, Egypt, 2026.

## Licence

- **Firmware, SPICE model, Proteus and KiCad files**: [MIT](LICENSE).
- **Report, figures and photos**: [CC BY 4.0](LICENSE-CC-BY-4.0.md). Reuse them freely with attribution.
