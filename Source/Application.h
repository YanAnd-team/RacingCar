#pragma once

#include "Globals.h"
#include "Timer.h"
#include <vector>

class Module;
class ModuleWindow;
class ModuleRender;
class ModuleAudio;
class ModuleFonts;
class ModulePhysics;
class ModuleGame;
class ModulePlayer;
class ModuleAI;

class Application
{
public:

	ModuleRender* renderer;
	ModuleWindow* window;
	ModuleAudio* audio;
	ModuleFonts* fonts;
	ModulePhysics* physics;
	ModuleGame* scene_intro;
	ModulePlayer* player;
	ModuleAI* ai;

private:

	std::vector<Module*> list_modules;

	// Real time not simulated yet. The physics consumes it in PHYSICS_DT steps
	float physics_accumulator = 0.0f;

public:

	Application();
	~Application();

	bool Init();
	update_status Update();
	bool CleanUp();

	// Called by ModuleRender when the world is drawn: screen space drawing of every module
	void DrawUI();

private:

	void AddModule(Module* module);
	update_status FixedUpdate();
};
