#pragma once

#include "Module.h"
#include "Globals.h"

// Player vehicle. Empty for now: the car arrives in step 2
class ModulePlayer : public Module
{
public:
	ModulePlayer(Application* app, bool start_enabled = true);
	virtual ~ModulePlayer();

	bool Start() override;
	update_status FixedUpdate(float dt) override;
	update_status Update() override;
	bool CleanUp() override;
};
