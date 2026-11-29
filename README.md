# Student

**Student** is a narrative psychological horror game built with **Unreal Engine 5.7**. You play as Xu Zhixia, a final-year boarding high-school science student pressured by his mother's expectations, his teacher's demands, and his classmates' judgment.

The game combines close right-shoulder exploration, environmental storytelling, collectible evidence, room-based puzzles, and chapter progression. It is designed without combat: tension comes from limited visibility, pursuit, and Xu's increasingly distorted perception of his surroundings.

## Overview

Xu Zhixia is trapped between his mother's demands and the unrelenting pressure to achieve perfect grades. His mother, Xu Guifang, calls every night to check his scores and monitors him through a dormitory camera.

Under that pressure, Xu begins to perceive a distorted second version of the school in which his fear takes physical form. Earplugs, a lens cloth, soda, and a small light offer limited ways to navigate, hide, or create space from the faceless figures pursuing him.

## Features

- A close, narrow right-shoulder third-person camera
- Six chapter-based story progression stages
- Environmental exploration and collectible records
- Room puzzles and timed ring sequences
- Pursuit by faceless classmates without a combat system
- Crouching, leaning, sprinting, light, and distraction mechanics
- Keyboard, mouse, and standard gamepad support
- Gamepad-aware HUD hints and journal navigation
- Two endings shaped by story choices and completed objectives
- Runtime-built rooms, props, text, and a protagonist stand-in
- A Blender utility for generating a protagonist static mesh

## Controls

### Keyboard and Mouse

| Key | Action |
| --- | --- |
| `WASD` | Move |
| Mouse | Look around |
| `Shift` | Sprint |
| `Ctrl` | Crouch |
| `Q` | Lean left |
| `E` | Lean right |
| `G` | Interact, place evidence, or stamp a seal |
| `F` | Use the small light |
| `Tab` / `Esc` | Close a note or the journal |
| `J` | Open or close the journal |
| `R` | Replay the ending corridor |

### Gamepad

| Gamepad Control | Action |
| --- | --- |
| Left stick | Move |
| Right stick | Look around |
| Press the left stick | Sprint |
| Right shoulder button | Crouch |
| D-pad left | Lean left |
| D-pad right | Lean right |
| Bottom face button (A / Cross) | Interact, place evidence, stamp a seal, or confirm a journal action |
| Left face button (X / Square) | Use the small light |
| Right face button (B / Circle) | Close a note or the journal |
| View / left special button | Open or close the journal |
| D-pad | Navigate journal tabs and selections |
| `R` | Replay the ending corridor |

The game uses Unreal Engine Enhanced Input mappings for gamepad movement, camera control, interactions, journal navigation, and close-note actions. The left and right stick axes use a 0.25 dead zone. Gameplay UI can switch between keyboard and gamepad hints based on the current input device.

The light makes faceless classmates retreat, crouching can break their line of sight, and soda can distract them for roughly 18 seconds. These actions are defenses or distractions, not attacks.

## Story Structure

### 1. Missed Calls

Collect the phone, three call transcripts, the duty records, and lens cloth. Stamp the first seal on the antechamber board before the hall opens.

### 2. The Empty Seat

Review Jiang Wan's four notes and three class pages. Sit at the empty desk and stamp the seal in the duty room.

### 3. Treating

Use the coin to open the shop. Collect the receipts and ledger, then stamp the seal in the call room before the office accepts the paper.

### 4. The Unforgiven Score

Find three margin notes, Liang's letter, and three meeting pages. Return the seal to the empty seat before the long board opens.

### 5. The Board

Read four notices, then four more. Return the seal to the covered camera before the infirmary opens.

### 6. Two Doors

Review three old charts and complete Zhou's two-part conversation. Look at yourself in the light, then choose to throw the switch or close the closet from inside.

Jiang Wan's story is not a romance. The coin only opens the shop, and Lin Xiaoman's graduation means that returning her belongings does not change the outcome. Three optional essays can add a line to the leaving ending, but neither ending requires them.

## Endings

| Ending | Requirements |
| --- | --- |
| **Leave** | Complete Zhou's second conversation, sit at the empty desk, submit the paper, remove the earplugs, look at yourself in the light, and throw the switch by hand |
| **Shut In** | Complete Zhou's second conversation, then close the closet from inside |

The chapter seals, notices, old charts, and returned objects provide the context and progression for the final choice. High pressure alone does not create another ending.

## Getting Started

### Requirements

- Unreal Engine **5.7**
- Visual Studio or another compatible C++ build toolchain for recompiling source changes
- Blender **4.x** only if generating the optional protagonist mesh

### Run

```bash
git clone https://github.com/bookid284-art/Student.git
cd Student
```

1. Open `Student.uproject` in Unreal Engine 5.7.
2. Allow Unreal Engine to generate project files if prompted.
3. Open the project and press **Play**.

The rooms are assembled in code above the template level. No additional map reassignment or asset download is required.

## Project Structure

```text
Student/
├── Config/                         Unreal Engine configuration
├── Content/                        Assets, text, fonts, and generated content
├── Source/                         C++ targets and gameplay source
│   └── Student/
│       └── NightSchool/            Story and interaction implementation
├── Tools/
│   ├── Campus/                     Campus mesh-generation utility
│   └── Protagonist/                Xu Zhixia static-mesh generator
├── Student.uproject                Unreal Engine 5.7 project
├── README.md                       English project documentation
└── README_EN.md                    Alternate English README
```

## Technical Notes

- Gameplay code is located under `Source/Student/NightSchool/`.
- `UStudentInteractionComponent` performs interaction traces from the camera.
- The player camera is attached near the right shoulder instead of inside the character's head.
- Rooms use engine primitive shapes such as cubes, spheres, and cylinders.
- The cracked mirror and score sheets are drawn at runtime.
- Faceless classmates use the mannequin included in the project.
- Chinese text uses the bundled **Droid Sans Fallback** font from `Content/NightSchool/Fonts/`.
- The uniformed figure in the lit room can be generated with `Tools/Protagonist/generate.py`.
- Until the generated FBX is imported, the figure is represented by engine boxes in matching colors.
- Enhanced Input mappings support keyboard, mouse, standard gamepads, and mobile touch controls where enabled.
- Gamepad-specific keys are handled in the character and Slate UI code, including journal, note, and D-pad navigation.

## Generate the Protagonist Static Mesh

The generator requires Blender 4.x. Run it from the repository root:

```bash
blender --background --python Tools/Protagonist/generate.py
```

The script exports `SM_XuZhixia.fbx` to `Content/NightSchool/Characters/`.

Import it into Unreal Engine as a **Static Mesh**, and disable skeletal mesh and animation import. For detailed material names, export settings, and Unreal Editor instructions, see [`Tools/Protagonist/README.md`](Tools/Protagonist/README.md).

## Building Source Changes

1. Open `Student.uproject` or generate a Visual Studio solution.
2. Modify C++ under `Source/Student/`.
3. Build the project in Unreal Engine or in the IDE.
4. Run the game in the editor.
5. Verify movement, interactions, chapter state, puzzles, gamepad input, and both endings.

Avoid committing editor caches, local build products, or generated project files unless they are intentionally required by the repository.

## Assets and Licensing

- This project uses Unreal Engine 5.7 and engine-provided development assets.
- Droid Sans Fallback is bundled under `Content/NightSchool/Fonts/` and is distributed under Apache 2.0.
- This repository does not currently include a dedicated project license file.
- Review Unreal Engine and third-party asset terms before redistributing the project or derived commercial builds.

## Contributing

Contributions should preserve the close-camera presentation, narrative pacing, puzzle logic, and non-combat design.

Before submitting a change:

- Build cleanly in Unreal Engine 5.7.
- Test movement and all interactions.
- Verify chapter progression and both endings.
- Test keyboard/mouse and supported gamepad input.
- Document new assets, plugins, generated files, or setup requirements.

## Repository

- [GitHub repository](https://github.com/bookid284-art/Student)
- [Protagonist mesh generator](Tools/Protagonist/README.md)
- [Alternate English README](README_EN.md)
