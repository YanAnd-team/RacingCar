#pragma once

#include "Globals.h"
#include "box2d/box2d.h"

class Application;
class Module;
class PhysBody;

// Cars we can choose. All of them use the same physics, only the sprite and the size change
#define NUM_CAR_MODELS 6

struct CarModel
{
	const char* name;
	const char* texture_path;
	// Size of the physics box in pixels (the sprite is a bit wider because of the tyres)
	int width;
	int height;
};

extern const CarModel car_models[NUM_CAR_MODELS];

// A car of the race. The player and the AI use the same class
class Car
{
public:
	Car();
	~Car();

	// Creates the physics body. listener: module that receives the collisions of this car
	void Create(Application* app, int car_model, int x, int y, Module* listener);
	void Destroy();

	// Moves the car without physics (start grid, respawn). angle in radians, 0 = looking up
	void Teleport(int x, int y, float angle);
	// Clears laps, times... before a race
	void ResetRace();
	// One physics step. Called from the FixedUpdate of the module that owns the car
	void FixedUpdate(float dt);
	// World space
	void Draw() const;
	// Returns true if the nitro started (to play the sound)
	bool StartNitro();
	// Nitro pickup. Returns false if the car already has the max
	bool AddNitro();
	// Called by ModuleGame when the car touches a boost pad (inside the contact callback!)
	void HitBoostPad();
	bool IsBoosting() const;

	void GetPosition(int& x, int& y) const;
	Vector2 GetPositionPixels() const;
	float GetAngle() const;
	// m/s. Forward speed is negative when going backwards
	float GetSpeed() const;
	float GetForwardSpeed() const;
	// Unit vector where the front of the car looks
	b2Vec2 GetForward() const;
public:

	// Controls, written every frame by the player or the AI
	float throttle; // 0..1
	bool brake;     // brake, and reverse when stopped
	float steer;    // -1 left ... 1 right

	// Race info (ModuleGame updates it)
	const char* name;
	bool is_player;
	int next_checkpoint;
	int last_checkpoint;
	int checkpoints_passed; // since the start of the race
	int laps_done;
	double lap_start_time;  // race time when this lap started
	double lap_times[NUM_LAPS];
	bool finished;
	double finish_time;
	int finish_order;       // 1 = first to cross the line
	int position;           // current position in the race
	// The tyres are sliding sideways (drift)
	bool skidding;
	bool on_grass;
	int nitro_charges;
	float boost_timer;      // seconds of extra power left
	PhysBody* pbody;
	int model;

private:
	// Counts physics steps while drifting, to not leave a mark every step
	int skid_counter;
	bool pending_boost;
	Application* App;
};
