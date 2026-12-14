# DIY Record Player

Belt-drive record player with an automatic tonearm, built for
*How to Make (Almost) Anything* at ITU (Autumn 2026). Group Agrofert: Marek
Joukl, Rafael Rohal, Vojtěch Susický.

## Folders

| Folder | Contents |
|---|---|
| `player/` | Arduino code (upload this) |
| `design/` | 3D-print files (STL, STEP), laser-cut files (DXF), Fusion assembly, drawings, BOM |
| `results/` | Platter speed test data and graph |
| `report/` | Report (LaTeX) |

## Upload

1. Open `player/player.ino` in the Arduino IDE.
2. Install the **Servo** library (Library Manager).
3. Board: Arduino Uno. Upload.
4. Serial Monitor: 9600 baud.

## Buttons

| Button | Pin | Action |
|---|---|---|
| Platter | D3 | Start / stop the platter |
| Place | D11 | Put the needle on the record |
| Remove | D12 | Lift the needle and return the arm home |

## Pins

| Pin | Connected to |
|---|---|
| D2 | Speed hall sensor |
| D3 | Platter button |
| D4 / D5 / D13 | Platter driver STEP / EN / DIR |
| D6 / D7 | Tonearm driver STEP / DIR |
| D8 | Servo |
| A0 | Tonearm hall sensor (analog) |
| D10 | Lift button (not used) |
| D11 / D12 | Place / Remove buttons |

Power: 12 V to the stepper drivers and the Arduino VIN. Sensors, servo and
driver logic on 5 V.

## Demo

View the raiser mechanism on
[onshape](https://cad.onshape.com/documents/d6987aba300cc9671b511a26/w/65ffa4a2319595805856e172/e/c33e902d053f670968233817?renderMode=0&uiState=6b1fe9ac9c8bb8a63ddb3d95)
