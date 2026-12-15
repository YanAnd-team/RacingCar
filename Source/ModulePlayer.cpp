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
