#include "Globals.h"
#include "Application.h"
#include "ModuleWindow.h"
#include "ModuleRender.h"
#include <math.h>

ModuleRender::ModuleRender(Application* app, bool start_enabled) : Module(app, start_enabled)
{
	background = RAYWHITE;

	// Identity camera: world pixels == screen pixels until someone moves it
	camera = Camera2D{ 0 };
	camera.zoom = 1.0f;
}

// Destructor
ModuleRender::~ModuleRender()
{
}

// Called before render is available
bool ModuleRender::Init()
{
	LOG("Creating Renderer context");

	// The target of the camera appears at the centre of the screen
	camera.offset = Vector2{ SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };
	camera.target = camera.offset;

	return true;
}

// Render is the last module: its PreUpdate runs before any other Update draws
update_status ModuleRender::PreUpdate()
{
	BeginDrawing();
	ClearBackground(background);

	// Everything drawn from now on is in world space
	BeginMode2D(camera);

	return UPDATE_CONTINUE;
}

// PostUpdate: screen space UI on top of the world, then present the frame
update_status ModuleRender::PostUpdate()
{
	EndMode2D();

	App->DrawUI();

	EndDrawing();

	return UPDATE_CONTINUE;
}

// Called before quitting
bool ModuleRender::CleanUp()
{
	return true;
}

void ModuleRender::SetBackgroundColor(Color color)
{
	background = color;
}

void ModuleRender::CenterCamera(Vector2 world_position)
{
	camera.target = world_position;
}

void ModuleRender::DrawCentered(Texture2D texture, float x, float y, float angle, Color tint) const
{
	Rectangle source = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
	Rectangle dest = { x, y, (float)texture.width, (float)texture.height };
	Vector2 origin = { texture.width / 2.0f, texture.height / 2.0f };

	DrawTexturePro(texture, source, dest, origin, angle, tint);
}

void ModuleRender::DrawCenteredFrame(Texture2D texture, int frame, int num_frames, float x, float y, float angle, Color tint, float scale) const
{
	float frame_width = (float)(texture.width / num_frames);

	Rectangle source = { frame * frame_width, 0.0f, frame_width, (float)texture.height };
	Rectangle dest = { x, y, frame_width * scale, texture.height * scale };
	Vector2 origin = { frame_width * scale / 2.0f, texture.height * scale / 2.0f };

	DrawTexturePro(texture, source, dest, origin, angle, tint);
}
