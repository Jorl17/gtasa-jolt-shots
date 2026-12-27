# Jolt Shots

Makes shots and punches hit people who are falling, lying on the ground or getting up when [Jolt Physics SA](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395) is installed. Without this add-on, normal bullets go through them.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [Jolt Physics SA](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395), the build of 26 October 2026.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.JoltShots.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Jolt Shots`, and copy `AppRecipes.JoltShots.asi` into it.
4. Start the game. Then open `AppRecipes.JoltShots.log`, which is in the same folder. The line `1.1.0: shots on, punches on.` means that the add-on works.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** [Jolt Physics](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395) turns off the normal collision of a person while they fall, lie on the ground and get up. When you shoot, the game searches along the path of the bullet and leaves out everyone without collision, except the dead. So a shot goes through a living person in one of these moments. Only the bullets of [Jolt Physics](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395), a setting of that mod, hit them.

**The fix.** At one place in that search the game calls `CPed::IsAlive`. For a person whom [Jolt Physics](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395) is moving, we return "no" there. The shot is then tested against the current position of the bones, as for a dead body. The search for people near a punch, a kick or a swing with a weapon has the same question, and we answer it in the same way.

The log contains the first 20 people for shots and for punches. With another build of [Jolt Physics](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395), nothing changes.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x54FF60` | `GET_PED_HANDLE` | int __cdecl CPools::GetPedRef(CPed *) |
| `0x567072` | `IS_ALIVE_CALL` | in CWorld::ProcessLineOfSightSectorList |
| `0x5E0170` | `IS_ALIVE` | bool __thiscall CPed::IsAlive() |
| `0x6242CB` | `IS_ALIVE_CALL_OF_FIGHT` | in CTaskSimpleFight::FightStrike |

### Offsets in JoltPhysics.SA.asi of 26 October 2026

The offsets count from the start of the loaded file:

| Address | Name in the source | What it is |
|---|---|---|
| `0x1C3C90` | `JOLT_IS_MOVING` | bool __cdecl (int ped_handle), true for each person whom [Jolt Physics](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395) is moving |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test runs the search from your own `gta_sa.exe` with the check from your own `JoltPhysics.SA.asi`, before and after the change. It does not start the game:

    test_jolt_shots.exe <gta_sa.exe> <JoltPhysics.SA.asi>

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
