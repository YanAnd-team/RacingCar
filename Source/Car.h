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

	// World space
	void Draw() const;

public:

	PhysBody* pbody;
	int model;

private:

	Application* App;
};
