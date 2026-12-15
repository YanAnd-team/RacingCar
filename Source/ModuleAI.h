#pragma once

#include "Module.h"
#include "Globals.h"
#include "Car.h"

// The "brain" of one AI car
struct AIDriver
{
	int target;          // waypoint where it is going
	float offset_x;      // random offset added to the waypoint, so the cars don't drive in a line
	float offset_y;
};

// Opponents. They use the same Car as the player, only the controls come from here
class ModuleAI : public Module
{
public:
	ModuleAI(Application* app, bool start_enabled = true);
	~ModuleAI();

	bool Start() override;
	update_status FixedUpdate(float dt) override;
	update_status Update() override;
	bool CleanUp() override;

	// Puts the AI cars on the grid with models different from the player's one
	void PrepareRace(int player_model);

public:

	Car cars[NUM_AI_CARS];

private:

	void Drive(int index);
	void NewOffset(AIDriver& driver);

	AIDriver drivers[NUM_AI_CARS];
};
