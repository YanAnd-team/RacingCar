#include "Globals.h"
#include "Application.h"
#include "ModulePlayer.h"
#include "ModuleGame.h"
#include "ModuleAudio.h"
#include "ModuleRender.h"
#include "ModulePhysics.h"
#include "TrackData.h"

#include <math.h>
// Camera: how far in front of the car it looks (seconds of movement) and how fast it follows
#define CAMERA_LOOK_AHEAD 0.35f
#define CAMERA_SPEED      6.0f
// Hits slower than this (m/s) don't make noise
#define IMPACT_MIN_SPEED 2.5f

// Used for the pitch of the engine sound
#define ENGINE_SOUND_MAX_SPEED 11.0f
ModulePlayer::ModulePlayer(Application* app, bool start_enabled) : Module(app, start_enabled)
{
	impact_fx = 0;
	nitro_fx = 0;
	engine_loop = 0;
	skid_loop = 0;
	last_impact_time = 0.0;
}

ModulePlayer::~ModulePlayer()
{
}

// Load assets
bool ModulePlayer::Start()
{
	LOG("Loading player");	
	impact_fx = App->audio->LoadFx("Assets/Audio/Fx/car_impact.wav");
	nitro_fx = App->audio->LoadFx("Assets/Audio/Fx/turbo.wav");
	engine_loop = App->audio->LoadLoop("Assets/Audio/Fx/engine_loop.ogg");
	skid_loop = App->audio->LoadLoop("Assets/Audio/Fx/tire_skid_loop.ogg");
	// First car of the list on the start grid, the title screen can change it
	PrepareRace(0);
	return true;
}

void ModulePlayer::PrepareRace(int model)
{
	int x = start_slots[PLAYER_START_SLOT][0];
	int y = start_slots[PLAYER_START_SLOT][1];

	// Each model has a different size, so we need a new body when it changes
	if (car.pbody == NULL || car.model != model)
	{
		car.Destroy();
		car.Create(App, model, x, y, this);
	}
	car.Teleport(x, y, 0.0f);
	car.ResetRace();
	car.name = "YOU";
	car.is_player = true;
	camera_target = car.GetPositionPixels();
}

// Unload assets
bool ModulePlayer::CleanUp()
{
	LOG("Unloading player");
	car.Destroy();
	return true;
}
// Before the physics steps of this frame: the controls are ready for them
update_status ModulePlayer::PreUpdate()
{
	ReadInput();

	return UPDATE_CONTINUE;
}

// Physics: apply forces here, once per physics step
update_status ModulePlayer::FixedUpdate(float dt)
{
	car.FixedUpdate(dt);

	return UPDATE_CONTINUE;
}

// Input that is not physics and drawing (world space)
update_status ModulePlayer::Update()
{
	car.Draw();
	UpdateSounds();
	UpdateCamera();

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

	if (IsKeyPressed(KEY_SPACE) && car.StartNitro())
		App->audio->PlayFx(nitro_fx);

	// Stuck in a corner: back to the last checkpoint
	if (IsKeyPressed(KEY_R))
		App->scene_intro->RespawnCar(&car);
}
void ModulePlayer::UpdateCamera()
{
	Vector2 pos = car.GetPositionPixels();
	b2Vec2 velocity = car.pbody->body->GetLinearVelocity();

	// Look a bit in front of the car, so we see the next corner earlier
	float wanted_x = pos.x + velocity.x * PIXELS_PER_METER * CAMERA_LOOK_AHEAD;
	float wanted_y = pos.y + velocity.y * PIXELS_PER_METER * CAMERA_LOOK_AHEAD;

	// Move only a part of the way every frame: smooth camera
	float t = CAMERA_SPEED * GetFrameTime();
	if (t > 1.0f)
		t = 1.0f;
	camera_target.x += (wanted_x - camera_target.x) * t;
	camera_target.y += (wanted_y - camera_target.y) * t;

	// Round it: with half pixels the pixel art shakes
	App->renderer->CenterCamera(Vector2{ roundf(camera_target.x), roundf(camera_target.y) });
}void ModulePlayer::UpdateSounds()
{
	GameState state = App->scene_intro->GetState();
	bool engine_on = (state == GameState::COUNTDOWN || state == GameState::RACE);

	if (engine_on)
	{
		// Faster car = higher pitch
		float ratio = car.GetSpeed() / ENGINE_SOUND_MAX_SPEED;
		if (ratio > 1.5f)
			ratio = 1.5f;

		App->audio->PlayLoop(engine_loop);
		App->audio->SetLoopPitch(engine_loop, 0.7f + ratio * 0.8f);
		App->audio->SetLoopVolume(engine_loop, 0.5f);
	}
	else
	{
		App->audio->StopLoop(engine_loop);
	}

	// Tyres sliding on the floor
	if (engine_on && car.skidding && car.GetSpeed() > 3.0f)
	{
		App->audio->PlayLoop(skid_loop);
		App->audio->SetLoopVolume(skid_loop, 0.6f);
	}
	else
	{
		App->audio->StopLoop(skid_loop);
	}
}
void ModulePlayer::OnCollision(PhysBody* bodyA, PhysBody* bodyB)
{
	if (bodyB == NULL)
		return;

	// Sensors (checkpoints, pickups...) are not hits
	b2Fixture* fixture = bodyB->body->GetFixtureList();
	while (fixture != NULL)
	{
		if (fixture->IsSensor())
			return;
		fixture = fixture->GetNext();
	}

	b2Vec2 relative = bodyA->body->GetLinearVelocity() - bodyB->body->GetLinearVelocity();

	// Some time between sounds, sliding along a wall touches many segments of the chain
	if (relative.Length() > IMPACT_MIN_SPEED && GetTime() - last_impact_time > 0.25)
	{
		App->audio->PlayFx(impact_fx);
		last_impact_time = GetTime();
	}
}
