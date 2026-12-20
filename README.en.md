# Rasterizer from Scratch in C++

This repository contains the code for the video series **Rasterizer from Scratch in C++** on the Rewheel Lab YouTube channel. We build a software rasterizer without a GPU, starting with drawing points and working up to a 3D world with shadows, transparency, and realistic materials.

## Requirements

- Visual Studio Community with the **Desktop development with C++** workload installed

No other tools or libraries are needed.

## How to run the code

1. Click the green **Code** button on this page and choose **Download ZIP**.
2. Right-click the downloaded ZIP file and choose **Extract All**.
3. Open the folder for the episode you want to watch, then double-click its `.sln` file.
4. When Visual Studio opens, press **F5**.

## Episode folders

Each episode has two folders:

- `epXX_start` contains the code from the beginning of the episode. Follow along with the video and build the program from here.
- `epXX_done` contains the code from the end of the episode. Compare your code with this folder if something does not work.

If you get stuck in one episode, you can continue from the `_start` folder of a later episode.

## Experiment programs for the extra episodes

The `extra/` folder contains the experiment programs used in the extra episodes. Each folder is one Visual Studio project: double-click its `.sln` file and press F5.

`extra/fill_rule` (the extra episode "The Fill Rule") adds two things to the triangle filling of Rasterizer Episode 4: a switch for the rule that decides which triangle paints a pixel that lies exactly on an edge (the fill rule), and a zoomed view. Choose a picture with the 1 to 5 keys, and switch the rule with T (top-left rule), B (bottom-right rule), G (paint only "> 0"), and E (paint ">= 0"). V switches the view: one picture, two pictures side by side, or the differences in red. Z and X zoom in and out, and the arrow keys move the view. C shows the pixel borders and the marks at the pixel centers, W draws the edges of the triangles, and A shows how many times each pixel was painted (pixels painted twice look brighter). Esc quits.

`extra/bresenham` (the extra episode "Bresenham: Drawing Lines with Integers Only") places the line drawing of Rasterizer episode #02 (DDA) next to Bresenham's line algorithm, which draws lines with integers only, and highlights the pixels that differ in red. Keys 1 to 4 switch scenes (1: the #02 fireworks side by side, 2: the same fireworks in one image with the differences in red, 3 and 4: one enlarged line that shows the accumulated error as numbers). V switches the view, and Z, X, and the arrow keys zoom and move. F counts the lines where DDA and Bresenham differ. The full list of keys is in the comment at the top of `main.cpp`.

`extra/matrix_conventions` (the extra episode "OpenGL and DirectX") swaps matrices with different conventions into the Sun, Earth, and Moon of Rasterizer episode #07 to see how the image changes. The matrices are copied from online examples: a right-handed perspective matrix, a translation matrix for row vectors, and a perspective matrix with depth from -1 to 1. Key 1 uses this channel's conventions (the same image as #07), and keys 2 to 7 switch the experiments (2 and 3: the right-handed perspective matrix, 4 and 5: the row-vector matrix and the multiplication order, 6 and 7: the depth of an approaching cube, with depth from 0 to 1 and from -1 to 1). V splits the screen, A shows the world axes, and T prints a table of depth by distance to the console window. Space pauses or resumes, R resets the time to 0, and Esc exits. The full list of keys is in the comment at the top of `main.cpp`.

`extra/early_z` (the extra episode "Early-Z and Its Enemies") lines up 10 rotating depth-buffer cubes from Rasterizer episode #08, one behind another, and counts how many times the color calculation (`shade`, which stands in for a game's pixel shader) is called while you change the order of the per-pixel work. Keys 1 to 7 switch the drawing method (1 and 2: Early-Z on, back to front and front to back, 3: a shader that writes depth, 4 and 7: shaders that use discard, 5: a Z prepass, 6: Early-Z off). O reverses the drawing order, and V switches between the normal image, the shade-call count, and the two side by side. L changes how heavy `shade` is, and P prints the current frame's numbers to the console window. Space pauses or resumes, R resets the time to 0, and Esc exits. The full list of keys is in the comment at the top of `main.cpp`.

`extra/z_fighting` (the extra episode "Z-Fighting and Depth Precision") uses the renderer up to Rasterizer episode #10 to draw a long, straight corridor. Posters float just one sheet of paper (0.2 mm) off the walls, and baseboards run along the bottom of the walls, so you can watch them lose to the wall (Z-fighting). The camera moves forward slowly by itself. Keys 1 to 3 set the near plane to 0.01, 0.1, or 1, and keys 4 to 6 set the far plane to 1000, 100, or 50. Z toggles reversed-Z (depth that is 1 near the camera and 0 far away), B toggles storing depth rounded to a 16-bit integer, and V splits the screen. W lights up in green the poster and baseboard pixels that lose to the wall. T prints a table of depth by distance, and C prints a table of the distance where the stripes start to appear, both to the console window. Space pauses or resumes, R puts the camera back at the start, and Esc exits. The full list of keys is in the comment at the top of `main.cpp`.

`extra/why_triangles` (the extra episode "Why Are Games Made of Triangles?") builds on the renderer up to Rasterizer episode #10 (depth buffer, light that depends on the direction of a face, and OBJ loading), and checks what happens when we draw quads instead of triangles. Filling a quad as it is (the triangle fill with 4 edge functions instead of 3) and the OBJ loading that splits quad faces into triangles were added for this experiment and are not part of the main series. Key 1 shows a model of a house and trees (`house.obj`; most of its faces are quads; this is the first scene), 2 one quad, and 3 bumpy ground. L switches between skipping quad faces (the #09 way of loading, which leaves the model full of holes) and splitting them into triangles. Q switches between filling the quad of scene 2 as a quad and splitting it into 2 triangles. Hold W or S to lift or lower corner 3 of the quad. X switches the diagonal used to split into triangles (0-2 or 1-3). E draws the edges of the triangles as lines, and F lights up different pixels (with triangles, pixels whose color differs from the image with the other diagonal turn yellow; when filling as a quad, pixels that 2 triangles would fill but the quad did not turn red). Space pauses or resumes the turning, and the Left and Right arrow keys turn it. I prints the current numbers, and M prints a table made by lifting the corner of the scene 2 quad by 6 amounts and turning it through 360 degrees, both to the console window. R goes back to the starting state, and Esc exits. The meaning of the numbers at the top left of the screen and the full list of keys are in the comment at the top of `main.cpp`.

`extra/retro_wobble` (the extra episode "Why Did PS1 Graphics Wobble?") uses the renderer up to Rasterizer episode #11 to draw a brick corridor, and uses switches that bring back the old way of drawing to find out what causes the warped, wobbling textures. The camera moves forward slowly by itself. P toggles perspective correction, and S toggles rounding the vertex positions on the screen to whole pixels. Keys 1 to 5 split the floor, walls, and posters into smaller triangles (1×1 to 16×16 per tile), and F limits the splitting to the tiles near the camera. E switches to the look of that era (no perspective correction, rounded vertices), and N turns everything back. V lights up the pixels whose color clearly differs from the image with everything turned back. T prints a vertex position, D the number of divisions, and M the size of the warping for each way of splitting, all to the console window. Space pauses or resumes, R puts the camera back at the start, and Esc exits. The full list of keys is in the comment at the top of `main.cpp`.

`extra/guard_band` (the extra episode "Guard Band") builds on the finished program of Rasterizer episode #12 (walking around a room) and compares ways to handle triangles that stick out of the screen. You switch between the guard-band mode (key 2, the default), which clips triangles only at the near plane as in #12 and throws away the parts outside the screen while filling, and the clip-all mode (key 1), added for this experiment, which clips against all six planes of the view frustum. Then you compare the number of clipped triangles, the number of filled pixels, and the time per frame. Walk with W, A, S, and D, and look around by dragging with the left mouse button or with the arrow keys (the same as #12). X toggles throwing away triangles that are fully outside before clipping, V toggles a pulled-back view that draws triangle outlines beyond the screen frame, and F toggles lighting up the pixels whose color differs from the other mode. While you hold C, the triangles made by clipping are colored. T walks a fixed path automatically. M prints a table counted with four settings, and I prints the current frame's numbers, both to the console window. R takes you back to the start, and Esc exits. The meaning of the numbers at the top left of the screen and the full list of keys are in the comment at the top of `main.cpp`.

## License

This project is licensed under the MIT License. See `LICENSE`. You may modify it and use it in your own projects.
