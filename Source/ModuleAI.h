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

	float stuck_timer;   // time almost stopped
	float reverse_timer; // time left going backwards to get out
	int stuck_count;     // if it gets stuck too many times we respawn it

	float skill;         // throttle on the straights (0..1)
	float nitro_wait;    // time until it can use nitro again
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

	void Drive(int index, float dt);
	void NewOffset(AIDriver& driver);
	void DrawDebug() const;

	AIDriver drivers[NUM_AI_CARS];
};
