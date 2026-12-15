
#include "Module.h"
#include "ModuleWindow.h"
#include "ModuleRender.h"
#include "ModuleAudio.h"
#include "ModuleFonts.h"
#include "ModulePhysics.h"
#include "ModuleGame.h"
#include "ModulePlayer.h"
#include "ModuleAI.h"

#include "Application.h"

Application::Application()
{
	window = new ModuleWindow(this);
	renderer = new ModuleRender(this);
	audio = new ModuleAudio(this, true);
	fonts = new ModuleFonts(this);
	physics = new ModulePhysics(this);
	scene_intro = new ModuleGame(this);
	player = new ModulePlayer(this);
	ai = new ModuleAI(this);

	// The order of calls is very important!
	// Modules will Init() Start() and Update in this order
	// They will CleanUp() in reverse order

	// Main Modules
	AddModule(window);
	AddModule(fonts); // needs the window
	AddModule(physics);
	AddModule(audio);

	// Scenes: the track is drawn before the cars
	AddModule(scene_intro);
	// AI cars before the player, so the player is drawn on top of them
	AddModule(ai);
	AddModule(player);

	// Rendering happens at the end
	AddModule(renderer);
}

Application::~Application()
{
	for (auto it = list_modules.rbegin(); it != list_modules.rend(); ++it)
	{
		Module* item = *it;
		delete item;
	}
	list_modules.clear();
}

bool Application::Init()
{
	bool ret = true;

	// Call Init() in all modules
	for (auto it = list_modules.begin(); it != list_modules.end() && ret; ++it)
	{
		Module* module = *it;
		ret = module->Init();
	}

	// After all Init calls we call Start() in all modules
	LOG("Application Start --------------");

	for (auto it = list_modules.begin(); it != list_modules.end() && ret; ++it)
	{
		Module* module = *it;
		ret = module->Start();
	}

	return ret;
}

// Call PreUpdate, FixedUpdate, Update and PostUpdate on all modules
update_status Application::Update()
{
	update_status ret = UPDATE_CONTINUE;

	for (auto it = list_modules.begin(); it != list_modules.end() && ret == UPDATE_CONTINUE; ++it)
	{
		Module* module = *it;
		if (module->IsEnabled())
		{
			ret = module->PreUpdate();
		}
	}

	if (ret == UPDATE_CONTINUE)
	{
		ret = FixedUpdate();
	}

	for (auto it = list_modules.begin(); it != list_modules.end() && ret == UPDATE_CONTINUE; ++it)
	{
		Module* module = *it;
		if (module->IsEnabled())
		{
			ret = module->Update();
		}
	}

	for (auto it = list_modules.begin(); it != list_modules.end() && ret == UPDATE_CONTINUE; ++it)
	{
		Module* module = *it;
		if (module->IsEnabled())
		{
			ret = module->PostUpdate();
		}
	}

	if (WindowShouldClose()) ret = UPDATE_STOP;

	return ret;
}

// Fixed timestep: the simulation always advances PHYSICS_DT per step, so it runs in real time
// at any fps. A slow frame runs several steps, a fast one may run none
update_status Application::FixedUpdate()
{
	update_status ret = UPDATE_CONTINUE;

	// Clamp long frames (window dragged, breakpoint...): better a short slow motion than
	// hundreds of steps in a row trying to catch up
	physics_accumulator += MIN(GetFrameTime(), PHYSICS_MAX_FRAME_TIME);

	while (physics_accumulator >= PHYSICS_DT && ret == UPDATE_CONTINUE)
	{
		// ModulePhysics steps the world in its FixedUpdate. The modules after it apply forces
		// that Box2D keeps for the next step (it clears them after every Step)
		for (auto it = list_modules.begin(); it != list_modules.end() && ret == UPDATE_CONTINUE; ++it)
		{
			Module* module = *it;
			if (module->IsEnabled())
			{
				ret = module->FixedUpdate(PHYSICS_DT);
			}
		}

		physics_accumulator -= PHYSICS_DT;
	}

	return ret;
}

void Application::DrawUI()
{
	for (Module* module : list_modules)
	{
		if (module->IsEnabled())
		{
			module->DrawUI();
		}
	}
}

bool Application::CleanUp()
{
	bool ret = true;
	for (auto it = list_modules.rbegin(); it != list_modules.rend() && ret; ++it)
	{
		Module* item = *it;
		ret = item->CleanUp();
	}

	return ret;
}

void Application::AddModule(Module* mod)
{
	list_modules.emplace_back(mod);
}
