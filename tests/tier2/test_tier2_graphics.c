// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors

// Assertions against the pixel buffers tier2_capture.c already captured.
// These never touch the engine -- see tier2_capture.h for why.
#include <stdlib.h>
#include "unity.h"
#include "tier2_capture.h"

static void assertColorWithin(unsigned char tolerance, CP_Color expected, CP_Color actual)
{
	TEST_ASSERT_UINT8_WITHIN(tolerance, expected.r, actual.r);
	TEST_ASSERT_UINT8_WITHIN(tolerance, expected.g, actual.g);
	TEST_ASSERT_UINT8_WITHIN(tolerance, expected.b, actual.b);
}

void test_tier2_graphics_clearbackground_fills_whole_canvas(void)
{
	CP_Color expected = CP_Color_Create(10, 20, 30, 255);
	assertColorWithin(2, expected, tier2_SamplePixel(SCN_CLEAR_BACKGROUND, 100, 100));
	assertColorWithin(2, expected, tier2_SamplePixel(SCN_CLEAR_BACKGROUND, 5, 5));
}

void test_tier2_graphics_drawpoint_follows_stroke_settings(void)
{
	// See Scn_DrawPoint in tier2_capture.c
	const CP_Color red = CP_Color_Create(255, 0, 0, 255);
	const CP_Color white = CP_Color_Create(255, 255, 255, 255);

	// Round cap: the middle is drawn, the corner of its bounding square isn't
	assertColorWithin(2, red, tier2_SamplePixel(SCN_DRAW_POINT, 50, 50));
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_POINT, 59, 59));
	// Square cap: the corner is drawn too
	assertColorWithin(2, red, tier2_SamplePixel(SCN_DRAW_POINT, 150, 50));
	assertColorWithin(2, red, tier2_SamplePixel(SCN_DRAW_POINT, 158, 58));
	// The rect drawn after the points still uses the fill color
	assertColorWithin(2, CP_Color_Create(0, 255, 0, 255), tier2_SamplePixel(SCN_DRAW_POINT, 100, 100));
	// Hidden by no stroke, not by no fill
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_POINT, 100, 150));
	assertColorWithin(2, red, tier2_SamplePixel(SCN_DRAW_POINT, 50, 150));
	// Red again after CP_Settings_Restore, not blue
	assertColorWithin(2, red, tier2_SamplePixel(SCN_DRAW_POINT, 150, 150));
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_POINT, 10, 10));
}

void test_tier2_graphics_drawline(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_LINE, 100, 100));
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_LINE, 100, 20));
}

void test_tier2_graphics_drawline_turned_90_degrees_with_translate_and_rotate(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_LINE_ROTATED, 100, 100));
	// The unrotated line would have passed through here; after a 90 degree
	// rotation about its midpoint it no longer does.
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_LINE_ROTATED, 20, 100));
}

void test_tier2_graphics_drawrect(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_RECT, 100, 100));
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_RECT, 10, 10));
}

void test_tier2_graphics_drawroundedrect_cuts_the_corners(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_ROUNDED_RECT, 100, 100));
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_ROUNDED_RECT, 63, 100));
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_ROUNDED_RECT, 100, 137));
	// The square's corner at (60, 60) is outside the radius-20 rounding
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_ROUNDED_RECT, 63, 63));
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_ROUNDED_RECT, 137, 137));
}

void test_tier2_graphics_drawrect_turned_45_degrees_with_translate_and_rotate(void)
{
	// Along the rotated long axis: still inside.
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_RECT_ROTATED, 125, 125));
	// Along the *original*, unrotated long axis: now outside.
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_RECT_ROTATED, 135, 100));
}

void test_tier2_graphics_drawcircle(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_CIRCLE, 100, 100));
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_CIRCLE, 10, 10));
}

void test_tier2_graphics_drawellipse_is_not_circular(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_ELLIPSE, 100, 100));
	// 35px above center: inside the half-width-60 horizontal reach but
	// outside the half-height-20 vertical reach -- proves w and h aren't
	// both being treated as the same radius.
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_ELLIPSE, 100, 135));
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_ELLIPSE, 150, 100));
}

void test_tier2_graphics_drawellipse_turned_90_degrees_with_translate_and_rotate(void)
{
	// Exactly swapped from the unrotated case above: the wide axis is now vertical.
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_ELLIPSE_ROTATED, 100, 135));
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_ELLIPSE_ROTATED, 150, 100));
}

void test_tier2_graphics_drawarc_goes_clockwise_from_the_right_and_has_no_fill(void)
{
	const CP_Color black = CP_Color_Create(0, 0, 0, 255);
	const CP_Color white = CP_Color_Create(255, 255, 255, 255);
	// Starts to the right of the center, ends below it, and is on the circle
	// half way between (just inside each end, where the line is not cut off)
	assertColorWithin(2, black, tier2_SamplePixel(SCN_DRAW_ARC, 180, 104));
	assertColorWithin(2, black, tier2_SamplePixel(SCN_DRAW_ARC, 104, 180));
	assertColorWithin(2, black, tier2_SamplePixel(SCN_DRAW_ARC, 156, 156));
	// The other three quarters of the circle are not drawn
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_ARC, 100, 20));
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_ARC, 20, 100));
	// And it is only a line, even with a red fill set
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_ARC, 140, 140));
}

void test_tier2_graphics_drawarc_with_a_negative_sweep_goes_counterclockwise(void)
{
	const CP_Color black = CP_Color_Create(0, 0, 0, 255);
	const CP_Color white = CP_Color_Create(255, 255, 255, 255);
	assertColorWithin(2, black, tier2_SamplePixel(SCN_DRAW_ARC_COUNTERCLOCKWISE, 180, 95));
	assertColorWithin(2, black, tier2_SamplePixel(SCN_DRAW_ARC_COUNTERCLOCKWISE, 156, 44));
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_ARC_COUNTERCLOCKWISE, 156, 156));
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_ARC_COUNTERCLOCKWISE, 104, 180));
}

void test_tier2_graphics_drawpie_fills_only_its_slice(void)
{
	const CP_Color red = CP_Color_Create(255, 0, 0, 255);
	const CP_Color white = CP_Color_Create(255, 255, 255, 255);
	assertColorWithin(2, red, tier2_SamplePixel(SCN_DRAW_PIE, 140, 140));
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_PIE, 60, 60));
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_PIE, 140, 60));
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_PIE, 60, 140));
}

void test_tier2_graphics_drawpie_in_corner_mode_uses_the_top_left(void)
{
	const CP_Color red = CP_Color_Create(255, 0, 0, 255);
	const CP_Color white = CP_Color_Create(255, 255, 255, 255);
	assertColorWithin(2, red, tier2_SamplePixel(SCN_DRAW_PIE_CORNER_MODE, 140, 140));
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_PIE_CORNER_MODE, 60, 60));
}

void test_tier2_graphics_drawbezier_bends_toward_its_control_points(void)
{
	const CP_Color black = CP_Color_Create(0, 0, 0, 255);
	const CP_Color white = CP_Color_Create(255, 255, 255, 255);
	// A straight line between the ends would be along y = 150
	assertColorWithin(2, black, tier2_SamplePixel(SCN_DRAW_BEZIER, 100, 52));
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_BEZIER, 100, 150));
	// Under the curve is empty: it is a line, with no fill
	assertColorWithin(2, white, tier2_SamplePixel(SCN_DRAW_BEZIER, 100, 100));
}

void test_tier2_graphics_drawtriangle(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_TRIANGLE, 100, 100));
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_TRIANGLE, 100, 20));
}

void test_tier2_graphics_drawtriangle_turned_180_degrees_with_translate_and_rotate(void)
{
	// Centroid stays inside any rotation about itself.
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_TRIANGLE_ROTATED, 100, 100));
	// The original apex was at y=50; after a 180 degree flip about the
	// centroid, the triangle's topmost edge is at y=75, so y=55 is now
	// above the entire shape.
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_TRIANGLE_ROTATED, 100, 55));
}

void test_tier2_graphics_drawquad(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_QUAD, 100, 100));
	// 35px above center: outside the axis-aligned square's half-size of 30.
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_QUAD, 100, 65));
}

void test_tier2_graphics_drawquad_turned_45_degrees_with_translate_and_rotate(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_QUAD_ROTATED, 100, 100));
	// Same point that was *outside* the unrotated square (35 > half-size
	// 30) is now *inside* the rotated diamond, whose reach along the pure
	// vertical axis grew to 30*sqrt(2) =~ 42.4.
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_DRAW_QUAD_ROTATED, 100, 65));
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_DRAW_QUAD_ROTATED, 100, 30));
}

void test_tier2_graphics_customshape_beginend(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_CUSTOM_SHAPE, 100, 100));
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_CUSTOM_SHAPE, 10, 10));
}

void test_tier2_graphics_endshape_closes_an_outline_without_fill(void)
{
	// The top edge, from the last vertex back to the first, is drawn
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_SHAPE_OUTLINE_CLOSED, 100, 70));
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_SHAPE_OUTLINE_CLOSED, 100, 130));
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_SHAPE_OUTLINE_CLOSED, 100, 100));
}

void test_tier2_graphics_endshapeopen_leaves_the_outline_open(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_SHAPE_OUTLINE_OPEN, 100, 130));
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_SHAPE_OUTLINE_OPEN, 100, 70));
}

// ---- Curves and holes in shapes ----
// See the Shape scenarios in tier2_capture.c for the geometry.

static const CP_Color kShapeRed = { 255, 0, 0, 255 };
static const CP_Color kShapeWhite = { 255, 255, 255, 255 };
static const CP_Color kShapeBlack = { 0, 0, 0, 255 };

void test_tier2_graphics_shape_quadratic_curve_bends_toward_its_control_point(void)
{
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_QUADRATIC, 100, 87));   // just under the middle of the curve
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_QUADRATIC, 100, 73)); // just over it
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_QUADRATIC, 30, 142));
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_QUADRATIC, 30, 120));
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_QUADRATIC, 100, 158)); // below the closing edge
}

void test_tier2_graphics_shape_bezier_curve_makes_an_s(void)
{
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_BEZIER, 59, 80));
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_BEZIER, 59, 63));
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_BEZIER, 141, 120));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_BEZIER, 141, 137));
}

void test_tier2_graphics_shape_curve_as_the_first_point_starts_there(void)
{
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_CURVE_FIRST, 60, 60));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_CURVE_FIRST, 100, 100));
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_CURVE_FIRST, 30, 30));
}

void test_tier2_graphics_shape_curve_with_endshapeopen_leaves_the_outline_open(void)
{
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_CURVE_OPEN, 100, 80));
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_CURVE_OPEN, 100, 150));
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_CURVE_OPEN, 100, 110));
}

void test_tier2_graphics_shape_hole_points_can_go_either_way_round(void)
{
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_HOLE_EITHER_WAY, 52, 100));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_HOLE_EITHER_WAY, 20, 100));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_HOLE_EITHER_WAY, 52, 70));
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_HOLE_EITHER_WAY, 147, 100));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_HOLE_EITHER_WAY, 180, 100));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_HOLE_EITHER_WAY, 147, 130));
}

void test_tier2_graphics_shape_hole_before_the_outline_works_too(void)
{
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_HOLE_FIRST, 100, 100));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_HOLE_FIRST, 40, 100));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_HOLE_FIRST, 100, 40));
}

void test_tier2_graphics_shape_holes_are_outlined_and_closed(void)
{
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_HOLES_OUTLINED, 60, 100));
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_HOLES_OUTLINED, 140, 100));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_HOLES_OUTLINED, 100, 100));
	assertColorWithin(2, kShapeBlack, tier2_SamplePixel(SCN_SHAPE_HOLES_OUTLINED, 20, 100));  // the outline's closing edge
	assertColorWithin(2, kShapeBlack, tier2_SamplePixel(SCN_SHAPE_HOLES_OUTLINED, 80, 100));  // the first hole
	assertColorWithin(2, kShapeBlack, tier2_SamplePixel(SCN_SHAPE_HOLES_OUTLINED, 120, 100)); // the second hole's closing edge
}

void test_tier2_graphics_shape_outline_points_after_a_hole_are_left_out(void)
{
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_OUTLINE_AFTER_HOLE, 100, 100)); // the hole
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_OUTLINE_AFTER_HOLE, 40, 40));     // the square
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_OUTLINE_AFTER_HOLE, 194, 40));  // no triangle
}

void test_tier2_graphics_shape_hole_reaching_outside_its_shape_is_filled_there(void)
{
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_HOLE_OUTSIDE, 100, 100));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_HOLE_OUTSIDE, 50, 100));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_HOLE_OUTSIDE, 140, 100));
}

void test_tier2_graphics_shape_overlapping_holes_fill_where_they_overlap(void)
{
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_HOLES_OVERLAP, 70, 100));
	assertColorWithin(2, kShapeWhite, tier2_SamplePixel(SCN_SHAPE_HOLES_OVERLAP, 130, 100));
	assertColorWithin(2, kShapeRed, tier2_SamplePixel(SCN_SHAPE_HOLES_OVERLAP, 100, 100));
}

// ---- Gradient fills ----

// Pixels in a region within tolerance of a color
static int countNear(int scenario, int x0, int y0, int x1, int y1, CP_Color c, int tolerance)
{
	int count = 0;
	for (int y = y0; y <= y1; ++y)
	{
		for (int x = x0; x <= x1; ++x)
		{
			const CP_Color p = tier2_SamplePixel(scenario, x, y);
			if (abs(p.r - c.r) <= tolerance && abs(p.g - c.g) <= tolerance && abs(p.b - c.b) <= tolerance)
			{
				++count;
			}
		}
	}
	return count;
}

void test_tier2_graphics_linear_gradient_goes_between_its_points_and_keeps_the_end_colors(void)
{
	assertColorWithin(8, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_GRADIENT_LINEAR, 5, 100)); // before the start
	assertColorWithin(8, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_GRADIENT_LINEAR, 21, 100));
	assertColorWithin(8, CP_Color_Create(128, 0, 128, 255), tier2_SamplePixel(SCN_GRADIENT_LINEAR, 100, 100)); // halfway
	assertColorWithin(8, CP_Color_Create(0, 0, 255, 255), tier2_SamplePixel(SCN_GRADIENT_LINEAR, 179, 100));
	assertColorWithin(8, CP_Color_Create(0, 0, 255, 255), tier2_SamplePixel(SCN_GRADIENT_LINEAR, 195, 100)); // after the end
	// It changes only along the line between the points
	assertColorWithin(8, CP_Color_Create(128, 0, 128, 255), tier2_SamplePixel(SCN_GRADIENT_LINEAR, 100, 10));
}

void test_tier2_graphics_radial_gradient_uses_diameters(void)
{
	assertColorWithin(8, CP_Color_Create(0, 200, 0, 255), tier2_SamplePixel(SCN_GRADIENT_RADIAL, 100, 100));   // the middle
	assertColorWithin(8, CP_Color_Create(0, 200, 0, 255), tier2_SamplePixel(SCN_GRADIENT_RADIAL, 118, 100));   // inside the inner 40
	assertColorWithin(8, CP_Color_Create(0, 100, 128, 255), tier2_SamplePixel(SCN_GRADIENT_RADIAL, 150, 100)); // halfway out
	assertColorWithin(8, CP_Color_Create(0, 0, 255, 255), tier2_SamplePixel(SCN_GRADIENT_RADIAL, 100, 182));   // outside the outer 160
	assertColorWithin(8, CP_Color_Create(0, 0, 255, 255), tier2_SamplePixel(SCN_GRADIENT_RADIAL, 195, 195));
}

void test_tier2_graphics_gradient_set_after_a_transform_moves_and_turns_with_it(void)
{
	// Turned 90 degrees: red at the top of the rect, blue at the bottom
	assertColorWithin(12, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_GRADIENT_TURNED, 100, 101));
	assertColorWithin(12, CP_Color_Create(128, 0, 128, 255), tier2_SamplePixel(SCN_GRADIENT_TURNED, 100, 120));
	assertColorWithin(12, CP_Color_Create(0, 0, 255, 255), tier2_SamplePixel(SCN_GRADIENT_TURNED, 100, 139));
	// and the same across a row
	assertColorWithin(12, CP_Color_Create(128, 0, 128, 255), tier2_SamplePixel(SCN_GRADIENT_TURNED, 85, 120));
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_GRADIENT_TURNED, 60, 120));
}

void test_tier2_graphics_gradient_set_before_a_transform_stays_where_it_is(void)
{
	// A rect turned 90 degrees, at x = 100: the same color from its top to its
	// bottom (a gradient that turned with it would change along it)
	assertColorWithin(12, CP_Color_Create(128, 0, 128, 255), tier2_SamplePixel(SCN_GRADIENT_FIXED, 100, 15));
	assertColorWithin(12, CP_Color_Create(128, 0, 128, 255), tier2_SamplePixel(SCN_GRADIENT_FIXED, 100, 105));
	// and the colors of x = 91 and x = 109 across it
	assertColorWithin(12, CP_Color_Create(139, 0, 116, 255), tier2_SamplePixel(SCN_GRADIENT_FIXED, 91, 60));
	assertColorWithin(12, CP_Color_Create(116, 0, 139, 255), tier2_SamplePixel(SCN_GRADIENT_FIXED, 109, 60));
	// A scaled rect: the colors of x = 135 and x = 165, not the whole gradient
	// squeezed into it
	assertColorWithin(12, CP_Color_Create(83, 0, 172, 255), tier2_SamplePixel(SCN_GRADIENT_FIXED, 135, 160));
	assertColorWithin(12, CP_Color_Create(45, 0, 210, 255), tier2_SamplePixel(SCN_GRADIENT_FIXED, 165, 160));
}

// ---- Turning around a point ----

void test_tier2_graphics_rotate_around_turns_what_is_drawn_around_the_point(void)
{
	const CP_Color red = CP_Color_Create(255, 0, 0, 255);
	const CP_Color white = CP_Color_Create(255, 255, 255, 255);

	// A bar across its own middle stands up: its ends are gone from the sides
	assertColorWithin(4, red, tier2_SamplePixel(SCN_ROTATE_AROUND, 50, 15));
	assertColorWithin(4, red, tier2_SamplePixel(SCN_ROTATE_AROUND, 50, 85));
	assertColorWithin(4, white, tier2_SamplePixel(SCN_ROTATE_AROUND, 15, 50));
	assertColorWithin(4, white, tier2_SamplePixel(SCN_ROTATE_AROUND, 85, 50));

	// A box away from the pivot swings around it: from 50 to the right of
	// (100, 50) to 50 below it
	assertColorWithin(4, red, tier2_SamplePixel(SCN_ROTATE_AROUND, 100, 100));
	assertColorWithin(4, white, tier2_SamplePixel(SCN_ROTATE_AROUND, 150, 50));
}

void test_tier2_graphics_rotate_around_adds_to_the_turn_and_restore_undoes_it(void)
{
	const CP_Color red = CP_Color_Create(255, 0, 0, 255);
	const CP_Color white = CP_Color_Create(255, 255, 255, 255);

	// Two turns of 90 degrees: from 50 to the right of (100, 170) to 50 to the left
	assertColorWithin(4, red, tier2_SamplePixel(SCN_ROTATE_AROUND, 50, 170));
	assertColorWithin(4, white, tier2_SamplePixel(SCN_ROTATE_AROUND, 150, 170));

	// After Restore, the next bar is not turned
	assertColorWithin(4, red, tier2_SamplePixel(SCN_ROTATE_AROUND, 172, 130));
	assertColorWithin(4, white, tier2_SamplePixel(SCN_ROTATE_AROUND, 160, 142));
}

void test_tier2_graphics_rotate_around_is_seen_by_world_to_screen(void)
{
	// (150, 100) is 50 right of the pivot (100, 100): turned 90 degrees
	// clockwise it is 50 below it
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, tier2_scalars.rotateAroundScreenX);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 150.0f, tier2_scalars.rotateAroundScreenY);
}

void test_tier2_graphics_fill_replaces_a_gradient_and_restore_brings_back_the_fill(void)
{
	assertColorWithin(4, CP_Color_Create(0, 200, 0, 255), tier2_SamplePixel(SCN_GRADIENT_FILL_SAVE_RESTORE, 50, 100));
	// x = 150 of a red-to-blue gradient across 200
	assertColorWithin(8, CP_Color_Create(64, 0, 191, 255), tier2_SamplePixel(SCN_GRADIENT_FILL_SAVE_RESTORE, 150, 100));
}

void test_tier2_graphics_gradient_text_uses_the_first_color_and_outlines_the_stroke(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.gradientGetFillIsFirstColor);
	assertColorWithin(4, CP_Color_Create(0, 0, 0, 255), tier2_SamplePixel(SCN_GRADIENT_TEXT_AND_STROKE, 10, 30)); // the outline
	// The "I" in the middle is red, the first color, not the purple the
	// gradient has there
	TEST_ASSERT_TRUE(countNear(SCN_GRADIENT_TEXT_AND_STROKE, 70, 60, 130, 180, CP_Color_Create(255, 0, 0, 255), 30) > 100);
	TEST_ASSERT_EQUAL_INT(0, countNear(SCN_GRADIENT_TEXT_AND_STROKE, 70, 60, 130, 180, CP_Color_Create(128, 0, 128, 255), 40));
}

void test_tier2_graphics_gradient_fades_to_transparent_without_a_dark_band(void)
{
	assertColorWithin(10, CP_Color_Create(255, 128, 128, 255), tier2_SamplePixel(SCN_GRADIENT_FADE_TO_TRANSPARENT, 100, 100));
	assertColorWithin(8, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_GRADIENT_FADE_TO_TRANSPARENT, 197, 100));
}

void test_tier2_graphics_shapes_and_text_after_an_image_keep_the_fill_color(void)
{
	assertColorWithin(4, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_FILL_AFTER_IMAGE, 150, 50));
	TEST_ASSERT_TRUE(countNear(SCN_FILL_AFTER_IMAGE, 110, 90, 170, 199, CP_Color_Create(255, 0, 0, 255), 30) > 100);
}
