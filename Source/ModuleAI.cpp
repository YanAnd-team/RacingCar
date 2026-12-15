#include "Globals.h"
#include "Application.h"
#include "ModuleAI.h"
#include "ModuleGame.h"
#include "ModulePhysics.h"
#include "TrackData.h"

#include <math.h>

// Distance (pixels) to say "waypoint reached"
#define WAYPOINT_RADIUS 160.0f
// Random offset of the waypoints (pixels)
#define WAYPOINT_OFFSET 45

// How much the AI turns for an angle (steer = angle * gain)
#define STEER_GAIN 2.5f

// Corners: if the next waypoint makes a turn bigger than this (radians) the AI lifts the throttle
#define SHARP_TURN 0.9f
#define CORNER_DISTANCE 350.0f
#define CORNER_SPEED 8.5f

#define STUCK_SPEED 1.0f
#define STUCK_TIME 1.0f
#define REVERSE_TIME 0.8f

// Each AI car drives a bit different
static const float ai_skills[NUM_AI_CARS] = { 0.96f, 0.93f, 0.90f };

ModuleAI::ModuleAI(Application* app, bool start_enabled) : Module(app, start_enabled)
{
	for (int i = 0; i < NUM_AI_CARS; ++i)
		drivers[i] = AIDriver{ 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1.0f, 0.0f };
}

ModuleAI::~ModuleAI()
{
}

bool ModuleAI::Start()
{
	LOG("Loading AI cars");

	PrepareRace(0);

	return true;
}

bool ModuleAI::CleanUp()
{
	LOG("Unloading AI cars");

	for (int i = 0; i < NUM_AI_CARS; ++i)
		cars[i].Destroy();

	return true;
}

void ModuleAI::PrepareRace(int player_model)
{
	for (int i = 0; i < NUM_AI_CARS; ++i)
	{
		// The models after the player's one
		int model = (player_model + 1 + i) % NUM_CAR_MODELS;
		int x = start_slots[i][0];
		int y = start_slots[i][1];

		if (cars[i].pbody == NULL || cars[i].model != model)
		{
			cars[i].Destroy();
			cars[i].Create(App, model, x, y, this);
		}

		cars[i].Teleport(x, y, 0.0f);
		cars[i].ResetRace();
		cars[i].name = car_models[model].name;
		cars[i].is_player = false;

		AIDriver& d = drivers[i];
		d.target = 0;
		d.stuck_timer = 0.0f;
		d.reverse_timer = 0.0f;
		d.stuck_count = 0;
		d.skill = ai_skills[i];
		d.nitro_wait = (float)GetRandomValue(3, 8);
		NewOffset(d);
	}
}

update_status ModuleAI::FixedUpdate(float dt)
{
	for (int i = 0; i < NUM_AI_CARS; ++i)
	{
		Drive(i, dt);
		cars[i].FixedUpdate(dt);
	}

	return UPDATE_CONTINUE;
}

update_status ModuleAI::Update()
{
	for (int i = 0; i < NUM_AI_CARS; ++i)
		cars[i].Draw();

	if (App->physics->IsDebug())
		DrawDebug();

	return UPDATE_CONTINUE;
}

void ModuleAI::NewOffset(AIDriver& driver)
{
	driver.offset_x = (float)GetRandomValue(-WAYPOINT_OFFSET, WAYPOINT_OFFSET);
	driver.offset_y = (float)GetRandomValue(-WAYPOINT_OFFSET, WAYPOINT_OFFSET);
}

// Writes the controls of one AI car (throttle, brake, steer), like a player with a keyboard
void ModuleAI::Drive(int index, float dt)
{
	Car& car = cars[index];
	AIDriver& d = drivers[index];

	car.throttle = 0.0f;
	car.brake = false;
	car.steer = 0.0f;

	if (!App->scene_intro->CarsCanDrive())
		return;

	Vector2 pos = car.GetPositionPixels();

	float tx = ai_waypoints[d.target][0] + d.offset_x;
	float ty = ai_waypoints[d.target][1] + d.offset_y;
	float dx = tx - pos.x;
	float dy = ty - pos.y;
	float dist = sqrtf(dx * dx + dy * dy);

	// Direction of the path after the target
	int next = (d.target + 1) % NUM_WAYPOINTS;
	float path_x = (float)(ai_waypoints[next][0] - ai_waypoints[d.target][0]);
	float path_y = (float)(ai_waypoints[next][1] - ai_waypoints[d.target][1]);

	// Reached, or already passed (the target is behind us looking along the path):
	// go to the next one. Without the second check a car that misses a waypoint turns around
	bool passed = (-dx * path_x + -dy * path_y) > 0.0f;
	if (dist < WAYPOINT_RADIUS || passed)
	{
		d.target = next;
		NewOffset(d);
		return;
	}

	// Angle between where the car looks and the target
	b2Vec2 forward = car.GetForward();
	float dir_x = dx / dist;
	float dir_y = dy / dist;
	float cross = forward.x * dir_y - forward.y * dir_x; // > 0: target on the right
	float dot = forward.x * dir_x + forward.y * dir_y;
	float angle = atan2f(cross, dot);

	car.steer = angle * STEER_GAIN;
	if (car.steer > 1.0f) car.steer = 1.0f;
	if (car.steer < -1.0f) car.steer = -1.0f;

	// How much the path turns at the target
	float path_length = sqrtf(path_x * path_x + path_y * path_y);
	float turn_cos = (dir_x * path_x + dir_y * path_y) / path_length;
	if (turn_cos > 1.0f) turn_cos = 1.0f;
	if (turn_cos < -1.0f) turn_cos = -1.0f;
	float turn = acosf(turn_cos);

	float speed = car.GetForwardSpeed();

	car.throttle = d.skill;
	if (fabsf(angle) > 1.0f && speed > 5.0f)
		car.brake = true; // looking the wrong way: brake
	else if (dist < CORNER_DISTANCE && turn > SHARP_TURN && speed > CORNER_SPEED)
		car.throttle = 0.0f; // corner coming: lift

	// Nitro on long straights
	d.nitro_wait -= dt;
	if (App->scene_intro->IsRacing() && car.nitro_charges > 0 && d.nitro_wait <= 0.0f && fabsf(angle) < 0.1f && dist > 800.0f)
	{
		car.StartNitro();
		d.nitro_wait = (float)GetRandomValue(4, 10);
	}

	// Stuck against a wall or another car: go backwards for a moment
	if (d.reverse_timer > 0.0f)
	{
		d.reverse_timer -= dt;
		car.throttle = 0.0f;
		car.brake = true;       // stopped + brake = reverse
		car.steer = -car.steer; // going backwards the steering is the opposite
		return;
	}

	if (fabsf(speed) < STUCK_SPEED)
		d.stuck_timer += dt;
	else
		d.stuck_timer = 0.0f;

	if (speed > 5.0f)
		d.stuck_count = 0;

	if (d.stuck_timer > STUCK_TIME)
	{
		d.stuck_timer = 0.0f;
		d.stuck_count++;

		if (d.stuck_count >= 3)
		{
			// Really stuck: back to the track like the R key of the player
			App->scene_intro->RespawnCar(&car);
			d.target = (App->scene_intro->GetRespawnWaypoint(&car) + 1) % NUM_WAYPOINTS;
			d.stuck_count = 0;
		}
		else
		{
			d.reverse_timer = REVERSE_TIME;
		}
	}
}

// F1: path of the AI and where each car is going
void ModuleAI::DrawDebug() const
{
	for (int i = 0; i < NUM_WAYPOINTS; ++i)
	{
		int next = (i + 1) % NUM_WAYPOINTS;
		DrawLine(ai_waypoints[i][0], ai_waypoints[i][1], ai_waypoints[next][0], ai_waypoints[next][1], SKYBLUE);
		DrawCircleLines(ai_waypoints[i][0], ai_waypoints[i][1], WAYPOINT_RADIUS, Fade(SKYBLUE, 0.5f));
		DrawText(TextFormat("%d", i), ai_waypoints[i][0] + 6, ai_waypoints[i][1] + 6, 20, SKYBLUE);
	}

	for (int i = 0; i < NUM_AI_CARS; ++i)
	{
		Vector2 pos = cars[i].GetPositionPixels();
		const AIDriver& d = drivers[i];
		float tx = ai_waypoints[d.target][0] + d.offset_x;
		float ty = ai_waypoints[d.target][1] + d.offset_y;
		DrawLineEx(pos, Vector2{ tx, ty }, 2.0f, MAGENTA);
		DrawCircle((int)tx, (int)ty, 6.0f, MAGENTA);
	}
}
