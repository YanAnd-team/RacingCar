#pragma once

#include "Module.h"
#include "Globals.h"
#include "Car.h"
// Player vehicle. Empty for now: the car arrives in step 2
class ModulePlayer : public Module
{
public:
	ModulePlayer(Application* app, bool start_enabled = true);
	virtual ~ModulePlayer();

	bool Start() override;
	update_status PreUpdate() override;
	update_status FixedUpdate(float dt) override;
	update_status Update() override;
	bool CleanUp() override;
	// The car hit something
	void OnCollision(PhysBody* bodyA, PhysBody* bodyB) override;
	// Puts the car on the start grid with the chosen model and clears the race data
	void PrepareRace(int model);
	// The player's car
	Car car;

private:

	void ReadInput();
	void UpdateCamera();
	void UpdateSounds();
	// Where the camera looks, it follows the car with a bit of delay
	Vector2 camera_target;
	// Sounds of the player
	uint32 impact_fx;
	uint32 nitro_fx;
	unsigned int engine_loop;
	unsigned int skid_loop;
	double last_impact_time;
};
