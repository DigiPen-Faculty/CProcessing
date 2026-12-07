# Lesson 2: Shapes and the coordinate system

![A street drawn from shapes over graph paper: a house with a path, a fence, a green hill, a rainbow and a yellow sun](images/lesson-02.png)

**You will make:** a street, drawn from shapes over graph paper, so you can read off where everything is. The house moves when you drag it. Then you'll explore a sheet of every shape CProcessing draws.

**You will learn:** where every shape goes, what the position modes do, how fill and stroke work, how to measure a drawing from one point, how to let a loop do the repeating, and why a drawing stays on the screen.

**Time:** about 60 minutes.

**You need:** [Lesson 1](Lesson-01-Your-First-Window).

**How to work: build it yourself, then explore.** Steps 1 to 6 build the street in the template's `main.c`: type each step's code where it says, and run it after each step. Then [Explore the lesson program](#explore-the-lesson-program) has a finished sheet of every shape to read and change. It's in your template, and on GitHub, as [examples/lessons/02_shapes/main.c](https://github.com/DigiPen-Faculty/CProcessing/blob/main/examples/lessons/02_shapes/main.c) ([how to run it](Examples#running-an-example)).

---

## Step 1: Graph paper

Every position is a pair of numbers, **x** and **y**, in pixels:

![The window's coordinates: (0, 0) at the top left, x to the right, y down](images/coordinates.png)

* (0, 0) is the **top left** corner.
* **x** grows to the right.
* **y** grows **down**. A bigger y is lower in the window. (It's the other way from a graph in math class.)
* The bottom right corner is (width, height), which you can ask for with `CP_System_GetWindowWidth()` and `CP_System_GetWindowHeight()`.

To see where things are, start with graph paper. Open the template's `main.c`. In `game_init`, change the window title to `"My street"`. Then replace the whole `game_update` function with this:

<!-- no-compile -->
```C
void game_update(void)
{
	float windowWidth = (float)CP_System_GetWindowWidth();
	float windowHeight = (float)CP_System_GetWindowHeight();

	CP_Graphics_ClearBackground(CP_Color_Create(135, 200, 235, 255));

	// Graph paper: a thin line every 50 pixels
	CP_Settings_StrokeWeight(1.0f);
	for (int i = 50; i < 800; i += 50)
	{
		CP_Graphics_DrawLine((float)i, 0.0f, (float)i, windowHeight); // up and down, at x = i
		CP_Graphics_DrawLine(0.0f, (float)i, windowWidth, (float)i);  // across, at y = i
	}
}
```

The first two lines ask the window how big it is. They give whole numbers (`int`), and the shapes want `float`s, so `(float)` turns them into floats. The loop runs with `i` at 50, 100, 150, and so on up to 750, and draws two lines each time: one down the window at x = `i`, and one across it at y = `i`. `CP_Settings_StrokeWeight(1.0f)` makes the lines 1 pixel thin (step 4 has more on outlines).

Run it. You should see a light blue window covered in squares, 50 pixels on a side: 16 across and 12 down. The fourth line from the left is x = 200, and the fourth from the top is y = 200.

> **Try it:** add `CP_Graphics_DrawCircle(0.0f, 0.0f, 100.0f);` and `CP_Graphics_DrawCircle(windowWidth, windowHeight, 100.0f);` at the end of `game_update`. Why are they cut off? (Only the part of a shape inside the window shows.) Then put a circle at (300, 200), after counting squares on the paper to find where that is: does it land where you expected? Take the three circles out again.

## Step 2: The shapes

Here is everything CProcessing draws. Every shape takes its numbers as `float`s, so write `100.0f`.

<!-- no-compile -->
```C
CP_Graphics_DrawPoint(x, y);                          // one dot
CP_Graphics_DrawLine(x1, y1, x2, y2);                 // a line between two points
CP_Graphics_DrawRect(x, y, width, height);            // a rectangle
CP_Graphics_DrawCircle(x, y, diameter);               // a circle
CP_Graphics_DrawEllipse(x, y, width, height);         // an oval
CP_Graphics_DrawTriangle(x1, y1, x2, y2, x3, y3);     // three corners
CP_Graphics_DrawQuad(x1, y1, x2, y2, x3, y3, x4, y4); // four corners, in order around the shape
CP_Graphics_DrawArc(x, y, diameter, startDegrees, sweepDegrees); // part of a circle's outline
CP_Graphics_DrawPie(x, y, diameter, startDegrees, sweepDegrees); // a slice of a circle
```

**The third number of a circle is how wide it is (the diameter), not the radius.** A circle of radius 50 is `DrawCircle(x, y, 100.0f)`. This is the most common surprise here.

Now the street. Add these lines at the end of `game_update`, after the loop:

<!-- no-compile -->
```C
	// The rainbow: three arcs, the top half of three circles
	CP_Graphics_DrawArc(560.0f, 540.0f, 440.0f, 180.0f, 180.0f);
	CP_Graphics_DrawArc(560.0f, 540.0f, 400.0f, 180.0f, 180.0f);
	CP_Graphics_DrawArc(560.0f, 540.0f, 360.0f, 180.0f, 180.0f);

	CP_Graphics_DrawCircle(680.0f, 110.0f, 100.0f);             // the sun
	CP_Graphics_DrawEllipse(620.0f, 560.0f, 520.0f, 220.0f);    // the hill
	CP_Graphics_DrawRect(400.0f, 570.0f, 800.0f, 60.0f);        // the ground

	CP_Graphics_DrawRect(160.0f, 500.0f, 120.0f, 80.0f);        // the walls
	CP_Graphics_DrawTriangle(90.0f, 460.0f, 160.0f, 400.0f, 230.0f, 460.0f); // the roof
	CP_Graphics_DrawRect(160.0f, 520.0f, 22.0f, 40.0f);         // the door
	CP_Graphics_DrawQuad(149.0f, 540.0f, 171.0f, 540.0f, 190.0f, 600.0f, 130.0f, 600.0f); // the path
	CP_Graphics_DrawRect(195.0f, 490.0f, 24.0f, 24.0f);         // the window
```

Run it. You should see a grey street on the graph paper: a sun at the top right, a hill, the ground along the bottom, a house with a door, a window and a path, and three thin rainbow lines. Find each one's numbers on the paper:

* **A circle, an ellipse and a rectangle** are placed by their **middle**. The sun's middle is at (680, 110). The ground is 800 wide and 60 tall, so its middle is at (400, 570): half of 800 across, and 30 up from the bottom of the window.
* **A triangle and a quad** take their **corners**. The roof's top is at (160, 400), and the path's four corners go round it in order: top left, top right, bottom right, bottom left.
* **An arc** is part of a circle's outline. It starts at an angle and goes clockwise by the sweep, and **0 degrees points right and 90 points down** (because y goes down). So from 180 (left), a sweep of 180 goes up over the top to the right: the top half of a circle, centered at (560, 540).

The shapes have a light grey fill and a black outline, the defaults. The outlines are thin because the graph paper set the stroke weight to 1, and **a setting stays set** until you change it, like the fill color in lesson 1.

> **Try it:** add a pie for a slice of pizza on the hill: `CP_Graphics_DrawPie(500.0f, 470.0f, 60.0f, 0.0f, 90.0f);`. Which slice is it? Change the sweep to 270, then to -90. (A negative sweep goes the other way.) Then take it out.

## Step 3: Measure from the corner

Working out the ground's middle took arithmetic. For a rectangle that lines up with an edge, its **top left corner** is easier, and the **position mode** chooses which one x and y mean:

![The same rectangle drawn at the same point in the two modes](images/position-modes.png)

* `CP_POSITION_CENTER` (the **default**) puts the middle of the shape at your x and y.
* `CP_POSITION_CORNER` puts the top left corner there.

`CP_Settings_RectMode` chooses one for rectangles, and `CP_Settings_EllipseMode` one for circles and ellipses. Lines, triangles, quads and points don't have a mode: their numbers are the points themselves.

Change the ground, the walls and the door to be placed by their corners. Replace the lines from `// the ground` to `// the window` with these:

<!-- no-compile -->
```C
	CP_Settings_RectMode(CP_POSITION_CORNER);                   // rectangles by their top left corner
	CP_Graphics_DrawRect(0.0f, 540.0f, 800.0f, 60.0f);          // the ground

	CP_Graphics_DrawRect(100.0f, 460.0f, 120.0f, 80.0f);        // the walls
	CP_Graphics_DrawTriangle(90.0f, 460.0f, 160.0f, 400.0f, 230.0f, 460.0f); // the roof
	CP_Graphics_DrawRect(149.0f, 500.0f, 22.0f, 40.0f);         // the door
	CP_Graphics_DrawQuad(149.0f, 540.0f, 171.0f, 540.0f, 190.0f, 600.0f, 130.0f, 600.0f); // the path

	CP_Settings_RectMode(CP_POSITION_CENTER);                   // the window by its middle
	CP_Graphics_DrawRect(195.0f, 490.0f, 24.0f, 24.0f);         // the window
```

Run it. The picture is the same, but the numbers are easier to read off the paper: the ground's top left corner is on the left edge at y = 540, and the walls' corner is at (100, 460). The window is easier by its middle, so the mode goes back to `CENTER` for it. **A mode stays set until you change it**, so set the one you need before each part.

> **Try it:** delete the `RectMode(CP_POSITION_CENTER)` line before the window. Where does the window go now, and why? Put it back. Then put `CP_Settings_EllipseMode(CP_POSITION_CORNER);` before the sun. Which way does the sun move, and how far? Where did the hill go, and why did it move at all? Take that line out again. [Coordinates and position modes](Coordinates-and-position-modes) has more.

## Step 4: Color it in

A shape has two looks: its **fill** (the inside) and its **stroke** (the outline). You choose them before drawing:

<!-- no-compile -->
```C
CP_Settings_Fill(CP_Color_Create(235, 205, 150, 255));    // the inside color
CP_Settings_Stroke(CP_Color_Create(70, 40, 30, 255));     // the outline color
CP_Settings_StrokeWeight(3.0f);                           // how thick the outline is
```

Or turn one off: `CP_Settings_NoStroke()` and `CP_Settings_NoFill()`. Setting a fill or a stroke color turns it back on. A line has no inside: it is *only* a stroke. So is an arc, which is why the rainbow is drawn with thick, colored strokes.

First make the graph paper fainter: add this line just before `CP_Settings_StrokeWeight(1.0f);`:

<!-- no-compile -->
```C
	CP_Settings_Stroke(CP_Color_Create(115, 180, 220, 255));
```

Then replace everything after the loop with the colored street:

<!-- no-compile -->
```C
	// The rainbow: three arcs, the top half of three circles
	CP_Settings_StrokeWeight(20.0f);
	CP_Settings_Stroke(CP_Color_Create(230, 70, 70, 255));
	CP_Graphics_DrawArc(560.0f, 540.0f, 440.0f, 180.0f, 180.0f);
	CP_Settings_Stroke(CP_Color_Create(250, 210, 70, 255));
	CP_Graphics_DrawArc(560.0f, 540.0f, 400.0f, 180.0f, 180.0f);
	CP_Settings_Stroke(CP_Color_Create(80, 120, 230, 255));
	CP_Graphics_DrawArc(560.0f, 540.0f, 360.0f, 180.0f, 180.0f);

	// The sun, the hill and the ground, with no outline
	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(255, 220, 80, 255));
	CP_Graphics_DrawCircle(680.0f, 110.0f, 100.0f);             // the sun
	CP_Settings_Fill(CP_Color_Create(90, 170, 90, 255));
	CP_Graphics_DrawEllipse(620.0f, 560.0f, 520.0f, 220.0f);    // the hill

	CP_Settings_RectMode(CP_POSITION_CORNER);                   // rectangles by their top left corner
	CP_Settings_Fill(CP_Color_Create(70, 140, 80, 255));
	CP_Graphics_DrawRect(0.0f, 540.0f, 800.0f, 60.0f);          // the ground

	// The house, with a dark brown outline
	CP_Settings_Stroke(CP_Color_Create(70, 40, 30, 255));
	CP_Settings_StrokeWeight(3.0f);
	CP_Settings_Fill(CP_Color_Create(235, 205, 150, 255));
	CP_Graphics_DrawRect(100.0f, 460.0f, 120.0f, 80.0f);        // the walls
	CP_Settings_Fill(CP_Color_Create(190, 60, 55, 255));
	CP_Graphics_DrawTriangle(90.0f, 460.0f, 160.0f, 400.0f, 230.0f, 460.0f); // the roof
	CP_Settings_Fill(CP_Color_Create(120, 75, 40, 255));
	CP_Graphics_DrawRect(149.0f, 500.0f, 22.0f, 40.0f);         // the door
	CP_Settings_Fill(CP_Color_Create(200, 190, 170, 255));
	CP_Graphics_DrawQuad(149.0f, 540.0f, 171.0f, 540.0f, 190.0f, 600.0f, 130.0f, 600.0f); // the path

	CP_Settings_RectMode(CP_POSITION_CENTER);                   // the window by its middle
	CP_Settings_Fill(CP_Color_Create(170, 220, 245, 255));
	CP_Graphics_DrawRect(195.0f, 490.0f, 24.0f, 24.0f);         // the window
```

Run it. You should see the street in color: a red, yellow and blue rainbow, a yellow sun, a green hill and ground, and a house with a red roof and dark brown outlines. The sun, the hill and the ground have no outline, which looks softer.

**Shapes drawn later cover shapes drawn earlier**, like layers of paper. That's why the graph paper is drawn first, so everything covers it, why the hill hides the bottom of the rainbow, and why the ground hides the bottom of the hill: back to front.

> **Try it:** before you change anything, guess: if the hill's two lines move to just before the rainbow, what will you see? Try it, then put them back. Then put `CP_Settings_NoFill();` and a thick orange stroke just before the sun. What's left of the sun? Why do the hill and the ground get an orange outline too? Take those lines out again.

## Step 5: Measure from one point

To move the house, every one of its numbers would have to change: the walls, the roof, the door, the path and the window. Instead, measure every part **from one point**, the top left corner of the walls. Add two variables at the top of the file, after the `#include`:

<!-- no-compile -->
```C
// Where the house is: the top left corner of its walls
float houseLeft = 100.0f;
float houseTop = 460.0f;
```

They're outside the functions so they keep their values from one frame to the next. (A variable made inside `game_update` starts again every frame.) Then write every part of the house as `houseLeft` or `houseTop` plus something. Replace the house's five shapes with these, and keep the color lines between them as they are:

<!-- no-compile -->
```C
	CP_Graphics_DrawRect(houseLeft, houseTop, 120.0f, 80.0f); // the walls
	CP_Graphics_DrawTriangle(houseLeft - 10.0f, houseTop, houseLeft + 60.0f, houseTop - 60.0f, houseLeft + 130.0f, houseTop); // the roof
	CP_Graphics_DrawRect(houseLeft + 49.0f, houseTop + 40.0f, 22.0f, 40.0f); // the door
	CP_Graphics_DrawQuad(houseLeft + 49.0f, houseTop + 80.0f, houseLeft + 71.0f, houseTop + 80.0f, houseLeft + 90.0f, houseTop + 140.0f, houseLeft + 30.0f, houseTop + 140.0f); // the path
	CP_Graphics_DrawRect(houseLeft + 95.0f, houseTop + 30.0f, 24.0f, 24.0f); // the window
```

Each number is the old one less 100 across or 460 down: the roof's top was (160, 400), and is now `houseLeft + 60` and `houseTop - 60`. Run it: the house is where it was. Now make it follow the mouse while the left button is held. Add this at the end of `game_update`:

<!-- no-compile -->
```C
	// Hold the left mouse button to move the house
	if (CP_Input_MouseDown(CP_MOUSE_LEFT))
	{
		houseLeft = CP_Input_GetMouseX();
		houseTop = CP_Input_GetMouseY();
	}
```

Run it and drag the house around. Two numbers move all of it. (In [Project 4](Project-04-Drawing-with-Functions), two numbers like these become what you give a function, `DrawFace(x, y)`, so you can draw as many faces as you like.)

Measuring from the window's size works the same way, so a drawing keeps working at any window size. Change the ground to:

<!-- no-compile -->
```C
	CP_Graphics_DrawRect(0.0f, windowHeight - 60.0f, windowWidth, 60.0f); // the ground
```

And when you need many of the same shape, **a loop does the repeating and arithmetic does the spacing**. Add a fence after the window, before the mouse code:

<!-- no-compile -->
```C
	// The fence: the same rectangle 12 times, each 26 pixels further along
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_Stroke(CP_Color_Create(90, 70, 50, 255));
	CP_Settings_StrokeWeight(2.0f);
	CP_Settings_Fill(CP_Color_Create(245, 240, 225, 255));
	for (int i = 0; i < 12; i++)
	{
		CP_Graphics_DrawRect(260.0f + i * 26.0f, 500.0f, 14.0f, 40.0f);
	}
```

`i` goes 0, 1, 2, ... 11, so the pickets' left edges are at 260, 286, 312, and so on. Change `12` to `20` and the fence grows.

Here is the whole program now. If yours doesn't build, or doesn't look like the picture at the top, compare them line by line. (Yours may still have the template's comments in `game_init`, `game_exit` and `main`. That's fine.)

```C
#include "cprocessing.h"

// Where the house is: the top left corner of its walls
float houseLeft = 100.0f;
float houseTop = 460.0f;

void game_init(void)
{
	CP_System_SetWindowSize(800, 600);
	CP_System_SetWindowTitle("My street");
}

void game_update(void)
{
	float windowWidth = (float)CP_System_GetWindowWidth();
	float windowHeight = (float)CP_System_GetWindowHeight();

	CP_Graphics_ClearBackground(CP_Color_Create(135, 200, 235, 255));

	// Graph paper: a thin line every 50 pixels
	CP_Settings_Stroke(CP_Color_Create(115, 180, 220, 255));
	CP_Settings_StrokeWeight(1.0f);
	for (int i = 50; i < 800; i += 50)
	{
		CP_Graphics_DrawLine((float)i, 0.0f, (float)i, windowHeight); // up and down, at x = i
		CP_Graphics_DrawLine(0.0f, (float)i, windowWidth, (float)i);  // across, at y = i
	}

	// The rainbow: three arcs, the top half of three circles
	CP_Settings_StrokeWeight(20.0f);
	CP_Settings_Stroke(CP_Color_Create(230, 70, 70, 255));
	CP_Graphics_DrawArc(560.0f, 540.0f, 440.0f, 180.0f, 180.0f);
	CP_Settings_Stroke(CP_Color_Create(250, 210, 70, 255));
	CP_Graphics_DrawArc(560.0f, 540.0f, 400.0f, 180.0f, 180.0f);
	CP_Settings_Stroke(CP_Color_Create(80, 120, 230, 255));
	CP_Graphics_DrawArc(560.0f, 540.0f, 360.0f, 180.0f, 180.0f);

	// The sun, the hill and the ground, with no outline
	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(255, 220, 80, 255));
	CP_Graphics_DrawCircle(680.0f, 110.0f, 100.0f);             // the sun
	CP_Settings_Fill(CP_Color_Create(90, 170, 90, 255));
	CP_Graphics_DrawEllipse(620.0f, 560.0f, 520.0f, 220.0f);    // the hill

	CP_Settings_RectMode(CP_POSITION_CORNER);                   // rectangles by their top left corner
	CP_Settings_Fill(CP_Color_Create(70, 140, 80, 255));
	CP_Graphics_DrawRect(0.0f, windowHeight - 60.0f, windowWidth, 60.0f); // the ground

	// The house, every part measured from houseLeft and houseTop
	CP_Settings_Stroke(CP_Color_Create(70, 40, 30, 255));
	CP_Settings_StrokeWeight(3.0f);
	CP_Settings_Fill(CP_Color_Create(235, 205, 150, 255));
	CP_Graphics_DrawRect(houseLeft, houseTop, 120.0f, 80.0f); // the walls
	CP_Settings_Fill(CP_Color_Create(190, 60, 55, 255));
	CP_Graphics_DrawTriangle(houseLeft - 10.0f, houseTop, houseLeft + 60.0f, houseTop - 60.0f, houseLeft + 130.0f, houseTop); // the roof
	CP_Settings_Fill(CP_Color_Create(120, 75, 40, 255));
	CP_Graphics_DrawRect(houseLeft + 49.0f, houseTop + 40.0f, 22.0f, 40.0f); // the door
	CP_Settings_Fill(CP_Color_Create(200, 190, 170, 255));
	CP_Graphics_DrawQuad(houseLeft + 49.0f, houseTop + 80.0f, houseLeft + 71.0f, houseTop + 80.0f, houseLeft + 90.0f, houseTop + 140.0f, houseLeft + 30.0f, houseTop + 140.0f); // the path

	CP_Settings_RectMode(CP_POSITION_CENTER);                   // the window by its middle
	CP_Settings_Fill(CP_Color_Create(170, 220, 245, 255));
	CP_Graphics_DrawRect(houseLeft + 95.0f, houseTop + 30.0f, 24.0f, 24.0f); // the window

	// The fence: the same rectangle 12 times, each 26 pixels further along
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_Stroke(CP_Color_Create(90, 70, 50, 255));
	CP_Settings_StrokeWeight(2.0f);
	CP_Settings_Fill(CP_Color_Create(245, 240, 225, 255));
	for (int i = 0; i < 12; i++)
	{
		CP_Graphics_DrawRect(260.0f + i * 26.0f, 500.0f, 14.0f, 40.0f);
	}

	// Hold the left mouse button to move the house
	if (CP_Input_MouseDown(CP_MOUSE_LEFT))
	{
		houseLeft = CP_Input_GetMouseX();
		houseTop = CP_Input_GetMouseY();
	}
}

void game_exit(void)
{
}

int main(void)
{
	CP_Engine_SetNextGameState(game_init, game_update, game_exit);
	CP_Engine_Run();
	return 0;
}
```

> **Try it:** give the house a chimney, measured from `houseLeft` and `houseTop`. Draw it before the roof, so the roof covers its bottom, then after it: what changes? Then make the fence's pickets alternate between tall and short, with their bottoms still on the ground. (Hint: `i % 2` is 0 for even `i` and 1 for odd `i`.)

## Step 6: The drawing stays

In lesson 1, you deleted `ClearBackground` and the moon left a trail. That's not only a mistake: **the window keeps its picture** from one frame to the next until something paints over it. Without the clear, whatever you draw builds up.

> **Try it:** comment out the `ClearBackground` line at the top of `game_update`, and drag the house. Why does it leave copies of itself? Move the mouse fast: why are there gaps between the copies? Put the clear back afterwards.

So there are two ways to make a program, and both are good:

* **Clear every frame and draw everything again** (lesson 1, and your street). Simple, and right for anything that moves.
* **Draw once and keep it.** Right for paintings, trails and drawings that build up. [examples/painting.c](https://github.com/DigiPen-Faculty/CProcessing/blob/main/examples/painting.c) is a whole paint program. It keeps the strokes in a picture of their own (an image it paints into), so the window can still be cleared every frame and the buttons drawn on top, and it fills the gaps with a line from where the mouse was last frame to where it is now.

---

## Explore the lesson program

The lesson program is a sheet of every shape over numbered graph paper, with a **red dot at every x and y each shape was given**. Run it the same way as any example, and keep your street to compare. Its `game_update` has one part for each of steps 1 to 5, each starting with a comment that says which.

![Every shape over a grid of coordinates, with red dots at the numbers each one was given, and a little house](images/lesson-02-sheet.png)

For each of these, guess first, then change the program and run it:

> **Try it:**
> * **The dots.** In the "every shape" part, the rectangle and the circle have one red dot each, and the triangle has three. Why? Where would the rectangle's dot be if it were drawn in `CORNER` mode?
> * **The quad.** Swap its last two corners (the third pair of numbers with the fourth). What shape will you get? Why does the order of the corners matter for a quad and not for a triangle?
> * **The modes.** In the "two modes" part, change the x and y of both rectangles to (0, 0). How much of each will still show?
> * **What covers what.** In the "fill and stroke" part, the triangle covers part of the circle. Move the triangle's lines to before the box. What will cover what now?

---

## Make it yours

Pick two or more.

1. **Your street.** Add to it: a tree from a rectangle and circles, clouds from ellipses, a second house with its own two variables (`house2Left` and `house2Top`). Or start over with a scene of your own: a castle, a city, the sea.
2. **Night.** Draw your street at night: a dark sky, a moon instead of the sun, stars in a loop, and yellow windows.
3. **A brick wall.** Draw rows of bricks, each row shifted half a brick. (A loop inside a loop: one for the rows, one for the bricks.)
4. **A checkerboard.** Eight rows of eight squares, alternating two colors. (`(row + column) % 2` is 0 or 1.)
5. **A face.** Build a face or a robot from shapes. Draw the eyes in a loop with a small change between them.

## Check yourself

* Where is (0, 0)? Does y grow up or down?
* `CP_Graphics_DrawCircle(100.0f, 100.0f, 50.0f)`: is 50 the radius or the diameter?
* What does `CP_POSITION_CORNER` change? Which shapes does it affect?
* Why does the hill hide the bottom of the rainbow, and not the other way round?
* What does `CP_Settings_NoStroke()` do to a line, or an arc?
* How would you draw eight circles in a row, 60 pixels apart?
* Why does changing `houseLeft` move the roof and the door too?
* Why do `houseLeft` and `houseTop` live outside the functions?
* Without `ClearBackground`, why does a drawing stay on the screen?

## Common mistakes

* **A circle is twice as big as you wanted.** The third number is the diameter.
* **A rectangle is half its size off from where you expected.** Check the rect mode. And remember that a mode, like a color, **stays set**: if one part of your code sets `CORNER` and the next one assumes `CENTER`, set it again.
* **Outlines you didn't ask for, or thinner than you expected.** A setting from earlier is still set, such as the graph paper's stroke weight of 1. Set what each part needs before drawing it.
* **A shape doesn't show.** Is its fill the same color as the background? Are `NoFill` and `NoStroke` both on? Did a later shape cover it?
* **A line or an arc doesn't show.** It is only a stroke: it needs a stroke color, and `NoStroke` turns it off.
* **Positions that come out as 0.** `i / 2` with whole numbers rounds down. Use `i / 2.0f` when you need the fraction.
* **One part of a drawing doesn't move with the rest.** One of its numbers is written out (`120.0f`) instead of measured from the point (`houseLeft + 60.0f`).
* **The house jumps back each frame.** `houseLeft` and `houseTop` were made inside `game_update`, so they start again every frame. Make them outside the functions.

**Next:** [Lesson 3: Color](Lesson-03-Color), or [Lesson 4: Input](Lesson-04-Input).
