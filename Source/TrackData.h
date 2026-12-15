#pragma once

// Track "Country" from Pixel Wheels. All coordinates are pixels of track_background.png

#define TRACK_WIDTH  3904
#define TRACK_HEIGHT 2368

// 1 pixel of the mask = 4x4 pixels of the track
#define TRACK_MASK_SCALE 4
#define TRACK_MINIMAP_SCALE 16

// Walls: two closed chains (x, y pairs)
static const int track_outer_fence[16] = {
	289, 735,
	289, 1889,
	416, 2016,
	3360, 2016,
	3487, 1888,
	3487, 864,
	3104, 480,
	544, 480
};

static const int track_inner_fence[18] = {
	861, 1311,
	1119, 1053,
	1376, 1055,
	1630, 1311,
	1952, 1311,
	2143, 1502,
	2912, 1502,
	2913, 1631,
	862, 1632
};

// Checkpoints: x1, y1, x2, y2. Checkpoint 0 is the finish line
#define NUM_CHECKPOINTS 8
static const int checkpoint_lines[NUM_CHECKPOINTS][4] = {
	{ 960, 1280, 256, 1280 },
	{ 965, 1235, 191, 662 },
	{ 1143, 1126, 715, 200 },
	{ 1341, 1138, 1622, 353 },
	{ 1790, 1550, 3096, 408 },
	{ 2888, 1539, 3543, 782 },
	{ 2894, 1607, 3539, 2249 },
	{ 905, 1580, 228, 2177 }
};

// Start grid: centre of each slot, cars look up
#define NUM_START_SLOTS 6
static const int start_slots[NUM_START_SLOTS][2] = {
	{ 544, 1376 },
	{ 672, 1440 },
	{ 544, 1504 },
	{ 672, 1568 },
	{ 544, 1632 },
	{ 672, 1696 }
};

// The AI cars use the slots 0, 1, 2
#define PLAYER_START_SLOT 3

// AI racing line, clockwise
#define NUM_WAYPOINTS 16
static const int ai_waypoints[NUM_WAYPOINTS][2] = {
	{ 600, 1200 },
	{ 640, 900 },
	{ 850, 760 },
	{ 1200, 760 },
	{ 1450, 800 },
	{ 2000, 1060 },
	{ 2500, 1290 },
	{ 2950, 1300 },
	{ 3180, 1380 },
	{ 3200, 1700 },
	{ 3100, 1840 },
	{ 2900, 1830 },
	{ 2000, 1830 },
	{ 1100, 1830 },
	{ 700, 1780 },
	{ 600, 1500 }
};

// Respawn waypoint after each checkpoint. It is always before the next checkpoint
static const int checkpoint_respawn_waypoint[NUM_CHECKPOINTS] = { 0, 1, 3, 5, 6, 8, 10, 15 };

// Boost pads: x, y, w, h (top left corner)
#define NUM_BOOST_PADS 1
static const int boost_pads[NUM_BOOST_PADS][4] = {
	{ 2880, 1728, 64, 192 }
};

// Nitro pickups: centre
#define NUM_PICKUPS 4
static const int pickup_spots[NUM_PICKUPS][2] = {
	{ 2400, 1760 },
	{ 2400, 1888 },
	{ 1625, 792 },
	{ 1577, 887 }
};
