# Racing Car

## Description

Top-view racing game made with **Box2D** and **raylib** for the Physics II subject (CITM - UPC), Project 02: Racing.

It is a remake of the first track ("Welcome!", championship "Country Life") of the open source game **Pixel Wheels**.
You race against 3 cars controlled by the AI, 3 laps. Finish first to win!

- Original game: https://agateau.itch.io/pixelwheels (source code: https://github.com/agateau/pixelwheels)
- Our source code: https://github.com/YanAnd-team/RacingCar

## Key Features

 - Car physics made with forces and impulses: engine, brakes, air drag, floor friction (static and dynamic) and tyre grip (the car drifts when the tyres can't hold it)
 - Grass slows you down (more floor friction and less grip than the road)
 - Nitro with SPACE (2 at the start, max 3), nitro bottles on the track and a boost pad (yellow arrows)
 - 3 AI opponents that follow a racing line, brake before the corners, use nitro and get out when they are stuck
 - Laps and checkpoints with Box2D sensors, time of every lap, current time and best lap / best race of the session
 - Positions in real time, minimap, results screen with win / lose
 - Sound effects (countdown, engine, tyres, hits, nitro, pickups, laps) and music
 - 6 cars to choose in the title screen
 - Debug mode (F1): all the physics shapes, the AI path and a mouse joint to drag the cars

## Controls

 - A / D or LEFT / RIGHT: steer (the car accelerates by itself, like in Pixel Wheels)
 - S / DOWN: brake (and reverse when stopped)
 - SPACE: nitro
 - R: go back to the track (after the last checkpoint)
 - ENTER: start / continue
 - A / D or LEFT / RIGHT in the title screen: choose your car
 - F1: debug mode (shapes + drag bodies with the mouse)
 - ESC: quit

## Rules

 - 3 laps, 4 cars. You start the last one.
 - You have to pass all the checkpoints in order, the lap only counts when you cross the finish line after all of them.
 - You win if you finish 1st. If you finish 2nd, 3rd or 4th you lose.
 - When the first car finishes, you have 40 seconds to finish too. If not: TIME OUT and you lose.
 - The best lap and best race times are kept while the game is open.

## Differences with the original

 - Only one track (the first one of Pixel Wheels) and no championship.
 - No weapons (gun, missile, mines) and no gift boxes. The bonus spots of the map give nitro bottles instead.
 - Nitro with SPACE: in Pixel Wheels the turbo is a bonus you have to pick up.
 - We added a brake/reverse key and a respawn key (R). Pixel Wheels has a helicopter that brings you back.
 - The physics is our own (one Box2D body per car with forces and impulses, not the code of Pixel Wheels).
 - The grass slows you down with friction; in the original the grass is only slower.
 - No multiplayer, no options menu, no records saved to a file (only for the session).
 - Minimap and session best times, the original does not have them.

## Developers

 - Weihao Yan (yanweihao136699-art) - car physics, driving and camera, title screen, HUD, sound and music, tyre marks and debug tools
 - Yixiang Lu (Renshengwuqu) - track and colliders, checkpoints and laps, AI cars, nitro and pickups, minimap and results screen

## Credits

All the graphics, sounds and music come from **Pixel Wheels** by Aurélien Gâteau. The Pixel Wheels assets are under CC BY-SA 4.0;
the music and two sounds were made by other artists, credited in https://github.com/agateau/pixelwheels/blob/master/docs/credits.md

 - Cars, tyres, turbo flame, nitro bottle, lap icon and the tileset of the track "Welcome!": Pixel Wheels (CC BY-SA 4.0).
   We exported the Aseprite files to PNG, put the tyres on the cars and made the track images
   (`track_background.png`, `track_foreground.png`, `track_mask.png`, `track_minimap.png`) from the Tiled map. These modified images are also CC BY-SA 4.0.
 - Music (from Pixel Wheels): "Lightspeed" by Thomas Tripon (menu), "Cosmo Blast" and "Core Descent (16-bit)" by FoxSynergy (race, victory) - https://opengameart.org/users/foxsynergy
 - Sounds (from Pixel Wheels): "Racing car engine sound loops" by domasx2, "Car tire squeal skid loop" by Tom Haigh, and the other effects of Pixel Wheels.
 - Font: "Press Start 2P" by CodeMan38 (SIL Open Font License, see `Assets/Common/font_press_start_2p_license.txt`).

## License

This project is licensed under an unmodified MIT license, which is an OSI-certified license that allows static linking with closed source software. Check [LICENSE](LICENSE) for further details.

The assets in the `Assets` folder are not MIT: they are licensed under Creative Commons BY-SA 4.0 (https://creativecommons.org/licenses/by-sa/4.0/), except the font (SIL Open Font License 1.1).
