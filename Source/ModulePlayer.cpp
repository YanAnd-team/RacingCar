#include "Globals.h"
#include "Application.h"
#include "ModulePlayer.h"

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
	return true;
}

// Unload assets
bool ModulePlayer::CleanUp()
{
	LOG("Unloading player");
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
