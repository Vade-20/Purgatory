<p align="center">
  <img src="Portfolio/Screenshots/01_Title_Screen.png" alt="Purgatory title screen" width="100%">
</p>

# PURGATORY

*Weigh the dead. Judge yourself.*

A VR game for Meta Quest, built in Unreal Engine 5.7. You are the Arbiter, standing on a floating dais between a stairway of light and a burning pit. One by one, souls step out of the great gate. Read what they did, question them, and decide: Heaven or Hell. There is no right answer, and when the line ends, one last soul is waiting.

## Screenshots

| | |
|---|---|
| ![A soul on trial](Portfolio/Screenshots/07_A_Soul_on_Trial.png) | ![Questioning the soul](Portfolio/Screenshots/08_Questioning_the_Soul.png) |
| ![The gate opens](Portfolio/Screenshots/06_The_Gate_Opens.png) | ![Testimony](Portfolio/Screenshots/09_Testimony.png) |
| ![Stairway to Heaven](Portfolio/Screenshots/04_Stair_to_Heaven.png) | ![The pit of Hell](Portfolio/Screenshots/05_Pit_of_Hell.png) |
| ![The ledger](Portfolio/Screenshots/11_The_Ledger.png) | ![Judge yourself](Portfolio/Screenshots/12_Judge_Yourself.png) |

More in [`Portfolio/Screenshots`](Portfolio/Screenshots).

## Features

- **Moral dilemmas, not puzzles.** 18 souls, from a mother who stole insulin for her son to a judge who enforced a law he believed was cruel. Each round draws 8 at random.
- **Question before you judge.** Every soul has two questions that can change how their story reads.
- **A ledger of your choices.** At the end, the game reflects on how you judged: mercy or principle, law or conscience.
- **The final soul is you.**
- **Settings in VR:** volume, snap turn, vibration, game speed and text speed.
- **Original sound and art direction.** Synthesised ambience and effects, and a violet-and-pearl world built from simple shapes.

## Controls

| Action | Quest controllers | Desktop |
|---|---|---|
| Point and choose | Trigger | Mouse and left click |
| Turn | Thumbstick left/right | Mouse |
| Re-centre view | Thumbstick click | |
| Settings | Menu button | Esc, Tab or M |

## Running it

**Requirements:** Unreal Engine 5.7 on Windows. For VR, a Meta Quest with Quest Link or Air Link. It also plays on the desktop.

1. Open `Purgatory.uproject` in Unreal Engine 5.7.
2. For VR, connect your Quest with Link, then choose **Play → VR Preview**.
3. For the desktop, just press **Play**.

The compiled game module is included, so the project opens without Visual Studio. To change the C++ code you'll need Visual Studio 2022 or later with the "Game development with C++" workload.

## Project layout

| Folder | What's inside |
|---|---|
| `Source/Purgatory` | All gameplay in C++: the world, the souls, the judgement flow and the VR interface |
| `Content/Purgatory` | Maps, materials, sounds, input and the title artwork |
| `Scripts` | Python tools that generate the audio, the title image, the assets and the gameplay video |
| `Art`, `Audio` | Source artwork and sound files |
| `Portfolio/Screenshots` | Screenshots from the game |
