#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModulePhysics.h"
#include "Car.h"

#include <math.h>

const CarModel car_models[NUM_CAR_MODELS] = {
	{ "RED LIGHTNING", "Assets/Sprites/Cars/car_red.png", 30, 56 },
	{ "ROADSTER", "Assets/Sprites/Cars/car_roadster.png", 30, 56 },
	{ "PICKUP", "Assets/Sprites/Cars/car_pickup.png", 30, 56 },
	{ "JEEP", "Assets/Sprites/Cars/car_jeep.png", 32, 52 },
	{ "BRGP42", "Assets/Sprites/Cars/car_old_f1.png", 26, 55 },
	{ "2-DEUCH", "Assets/Sprites/Cars/car_2cv.png", 30, 56 }
};

Car::Car()
{
	App = NULL;
	pbody = NULL;
	model = 0;
}

Car::~Car()
{
}

void Car::Create(Application* app, int car_model, int x, int y, Module* listener)
{
	App = app;
	model = car_model;

	const CarModel& m = car_models[model];

	// A box with the size of the car. Cars collide with walls, other cars and sensors
	pbody = App->physics->CreateRectangle(x, y, m.width / 2, m.height / 2, CATEGORY_CAR, CATEGORY_WALL | CATEGORY_CAR | CATEGORY_SENSOR);
	pbody->type = ColliderType::CAR;
	pbody->listener = listener;

	b2Fixture* fixture = pbody->body->GetFixtureList();
	fixture->SetRestitution(0.2f); // a small bounce against the walls
	fixture->SetFriction(0.3f);
}

void Car::Destroy()
{
	if (pbody != NULL)
	{
		App->physics->DestroyBody(pbody);
		pbody = NULL;
	}
}

void Car::Draw() const
{
	// For now a box with the size of the body, the sprite comes later
	int x, y;
	pbody->GetPosition(x, y);
	const CarModel& m = car_models[model];

	Rectangle rect = { (float)x, (float)y, (float)m.width, (float)m.height };
	Vector2 origin = { m.width / 2.0f, m.height / 2.0f };
	DrawRectanglePro(rect, origin, pbody->GetRotation() * RADTODEG, RED);
}