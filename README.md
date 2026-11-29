# The Inner Room

**The Inner Room** is a narrative psychological horror game built with **Unreal Engine 5.7**. The player is Xu Zhixia, a final-year boarding high school science student under relentless academic pressure. School, family expectations, isolation, and surveillance gradually distort his experience of a familiar campus.

The game combines close right-shoulder exploration, environmental storytelling, collectible evidence, room-based puzzles, and chapter progression. There is no combat: tension comes from limited visibility, pursuit, observation, and the choices made to confront or evade the unseen.

## Overview

Xu Zhixia is trapped between his mother's demands, his teacher's expectations, and the judgment of his classmates. His mother, Xu Guifang, calls every night to check his scores and watches him through a dormitory camera.

Under that pressure, Xu begins to perceive a distorted second version of the school, where malice takes physical form. Earplugs, a lens cloth, soda, and a small light provide limited ways to move, distract, and observe. Mr. Zhou, a retired infirmary worker, explains the two possible paths: leave through an opened door or remain hidden in the closet.

## Features

- A close, narrow right-shoulder third-person camera
- Six story chapters with seal-based progression
- Environmental exploration and collectible records
- Room puzzles, timed ring sequences, and optional clues
- Pursuit by faceless classmates without a combat system
- Crouching, leaning, sprinting, light, and distraction mechanics
- Two endings with requirements tied to story progress
- Runtime-built rooms, props, text, and the protagonist stand-in
- A Blender utility for generating a static protagonist mesh

## Controls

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
| `Tab` | Close a note or skip an introduction camera sequence |
| `R` | Replay the ending corridor |

The light makes the faceless classmates retreat, crouching can break their sight, and soda can distract them for roughly 18 seconds. These actions are never attacks.

## Story Structure

### 1. Missed Calls

Collect the phone, three call transcripts, duty records, and lens cloth. Stamp the first seal on the antechamber board before the hall opens.

### 2. The Empty Seat

Review Jiang Wan's four notes and three class pages. Sit at the empty desk and stamp the seal in the duty room.

### 3. Treating

Use the coin to open the shop. Collect its receipts and ledgers, then stamp the seal in the call room before the office accepts the paper.

### 4. The Unforgiven Score

Find three margin notes, Liang's letter, and three meeting pages. Return the seal to the empty seat before the long board opens.

### 5. The Board

Read four notices and then four more. Return the seal to the covered camera before the infirmary opens.

### 6. Two Doors

Review three old charts and complete Zhou's two-part conversation. Look at yourself in the light, then choose to throw the switch or close the closet from inside.

Jiang Wan's story is not a romance. The coin only opens the shop, and Lin Xiaoman's graduation means that returning her belongings does not change the outcome. Three optional essays can add one line to the leaving ending, but neither ending requires collecting them.

## Endings

| Ending | Requirements |
| --- | --- |
| **Leave** | Complete Zhou's second conversation, sit at the empty desk, submit the paper, remove the earplugs, look at yourself in the light, and throw the switch by hand |
| **Shut In** | Complete Zhou's second conversation, then close the closet from inside |

The five chapter seals, eight notices, three old charts, and three optional returned objects are not separate ending choices. They form the conditions and context that lead to the two final decisions.

## Getting Started

### Requirements

- Unreal Engine **5.7**
- Visual Studio or another compatible C++ build toolchain for recompiling source changes
- Blender **4.x** only if generating the optional protagonist mesh

### Run

1. Clone or download this repository.
2. Open `Student.uproject` in Unreal Engine 5.7.
3. Allow Unreal Engine to generate project files if prompted.
4. Open the project and press **Play**.

```bash
git clone https://github.com/bookid284-art/Student.git
cd Student
```

The rooms are assembled in code above the template level. No additional map reassignment or asset download is required.

### Controls During Play

- `WASD`: Move
- Mouse: Look
- `Shift`: Sprint
- `Ctrl`: Crouch
- `Q` / `E`: Lean left / right
- `G`: Interact
- `F`: Activate the small light
- `Tab`: Close text or skip the first room introduction
- `R`: Replay the corridor from an ending screen

## Project Structure

```text
Student/
├── Config/                         Unreal Engine configuration
├── Content/                        Assets, text, fonts, and generated content
├── Source/                         C++ target and gameplay source
│   └── Student/
│       └── NightSchool/            Main story and interaction implementation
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
- Faceless classmates use the mannequin already included in the project.
- Chinese text uses the bundled **Droid Sans Fallback** font from `Content/NightSchool/Fonts/`.
- The uniformed light-room figure can be generated by `Tools/Protagonist/generate.py`.
- Until the generated FBX is imported, the figure's position is represented by engine boxes in matching colors.

### Generate the Protagonist Static Mesh

The generator requires Blender 4.x. Run it from the repository root:

```bash
blender --background --python Tools/Protagonist/generate.py
```

The script exports `SM_XuZhixia.fbx` to `Content/NightSchool/Characters/`. Import it into the Unreal project as a **Static Mesh**, with skeletal mesh and animation import disabled.

See `Tools/Protagonist/README.md` for detailed material names, export settings, and Unreal Editor import steps.

## Building Source Changes

1. Open `Student.uproject` or generate a Visual Studio solution.
2. Modify C++ under `Source/Student/`.
3. Build the project in Unreal Engine or the IDE.
4. Run the game in the editor.
5. Verify movement, interactions, chapter state, puzzles, and both endings.

Avoid committing editor caches, local build products, or generated project files unless they are intentionally required by the repository.

## Assets and Licensing

- The project uses Unreal Engine 5.7 and engine-provided development assets.
- Droid Sans Fallback is bundled under `Content/NightSchool/Fonts/` and is distributed under Apache 2.0.
- This repository does not currently include a dedicated project license file.
- Check Unreal Engine and third-party asset terms before redistributing the project or derived commercial builds.

## Contributing

Contributions should preserve the close-camera presentation, narrative pacing, puzzle logic, and non-combat design.

Before submitting a change:

- Build cleanly in Unreal Engine 5.7.
- Test movement and all interactions.
- Verify chapter progression and both endings.
- Document new assets, plugins, generated files, or setup requirements.

## Links

- [GitHub repository](https://github.com/bookid284-art/Student)
- [Protagonist mesh generator](Tools/Protagonist/README.md)
- [Alternate English README](README_EN.md)
