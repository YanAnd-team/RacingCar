#pragma once
#include "Module.h"
#include "Globals.h"

// Frame order:
//   PreUpdate:  BeginDrawing + clear + BeginMode2D(camera)
//   Update / PostUpdate of every module: world space drawing, moved by the camera
//   PostUpdate: EndMode2D, then DrawUI() of every module (screen space), EndDrawing
class ModuleRender : public Module
{
public:
	ModuleRender(Application* app, bool start_enabled = true);
	~ModuleRender();

	bool Init() override;
	update_status PreUpdate() override;
	update_status PostUpdate() override;
	bool CleanUp() override;

	void SetBackgroundColor(Color color);

	// Centre the view on a world position, in pixels
	void CenterCamera(Vector2 world_position);

	// Draw a texture in world space centred on (x, y), rotated around its centre (degrees)
	void DrawCentered(Texture2D texture, float x, float y, float angle = 0.0f, Color tint = WHITE) const;
	void DrawCenteredFrame(Texture2D texture, int frame, int num_frames, float x, float y, float angle = 0.0f, Color tint = WHITE, float scale = 1.0f) const;

public:

	Color background;
	Camera2D camera;
};
