#include "Globals.h"
#include "Application.h"
#include "ModulePlayer.h"
#include "ModuleGame.h"
#include "ModuleRender.h"
#include "ModulePhysics.h"

#include <math.h>
// Camera: how far in front of the car it looks (seconds of movement) and how fast it follows
#define CAMERA_LOOK_AHEAD 0.35f
#define CAMERA_SPEED      6.0f
ModulePlayer::ModulePlayer(Application* app, bool start_enabled) : Module(app, start_enabled)
{
}

ModulePlayer::~ModulePlayer()
{
}

// Load assets
bool ModulePlayer::Start()
{
	LOG("Loading player");
	// TEMPORARY: start position until the start grid exists (#18)
	car.Create(App, 0, 0, 0, this);
	camera_target = car.GetPositionPixels();
	return true;
}

// Unload assets
bool ModulePlayer::CleanUp()
{
	LOG("Unloading player");
	car.Destroy();
	return true;
}

// Physics: apply forces here, once per physics step
update_status ModulePlayer::FixedUpdate(float dt)
{
	return UPDATE_CONTINUE;
}

// Input that is not physics and drawing (world space)
update_status ModulePlayer::Update()
{
	return UPDATE_CONTINUE;
}
void ModulePlayer::ReadInput()
{
	// Start from zero: no key = no throttle and no steering
	car.throttle = 0.0f;
	car.brake = false;
	car.steer = 0.0f;

	// No control before GO and after the finish line (the car just rolls)
	if (!App->scene_intro->IsRacing() || car.finished)
		return;

	// The car accelerates by itself, like in Pixel Wheels
	car.throttle = 1.0f;

	if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
		car.steer -= 1.0f;
	if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
		car.steer += 1.0f;
	if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
		car.brake = true;
}
