# Jolt Shots

Normal shots and punches hit people while [Jolt Physics](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395) is moving them.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [Jolt Physics SA](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395), the build of 26 October 2026.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Jolt Shots/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.JoltShots.asi 1.1.0: lets the normal shots and the punches of GTA San Andreas 1.0 US hit people whom Jolt Physics is
moving.

Jolt Physics turns off the collision of a person while they fall, lie on the ground and get up. In the search along the
path of a shot, the game leaves out everyone whose collision is off, except the dead. A shot at a living person in one of
those phases therefore goes through them, unless the bullets of Jolt are on.

The game asks CPed::IsAlive at one place in that search. For a person whom Jolt is moving, we answer no there, and the
game then tests the shot against the current position of the bones, as it does for a body.

The search for people near a punch, a kick or a swing with a weapon has the same question, and we give the same answer.

AppRecipes.JoltShots.log, next to the .asi, contains the first people for whom we did this.

## Addresses

What we read, call or change in `gta_sa.exe` 1.0 US, with the names from the source:

| Address | Name | |
|---|---|---|
| `0x54FF60` | `GET_PED_HANDLE` | int __cdecl CPools::GetPedRef(CPed *) |
| `0x567072` | `IS_ALIVE_CALL` | in CWorld::ProcessLineOfSightSectorList |
| `0x5E0170` | `IS_ALIVE` | bool __thiscall CPed::IsAlive() |
| `0x6242CB` | `IS_ALIVE_CALL_OF_FIGHT` | in CTaskSimpleFight::FightStrike |

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_jolt_shots.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
