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
	throttle = 0.0f;
	brake = false;
	steer = 0.0f;
	name = "CAR";
	is_player = false;

	ResetRace();
}

Car::~Car()
{
}

void Car::Create(Application* app, int car_model, int x, int y, Module* listener)
{
	App = app;
	model = car_model;

	const CarModel& m = car_models[model];

	// A box with the size of the car
// TODO: collision filter (category / mask) when ColliderType is in the project (#2)
	pbody = App->physics->CreateRectangle(x, y, m.width / 2, m.height / 2);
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
void Car::Teleport(int x, int y, float angle)
{
	b2Body* b = pbody->body;
	b->SetTransform(b2Vec2(PIXEL_TO_METERS(x), PIXEL_TO_METERS(y)), angle);
	b->SetLinearVelocity(b2Vec2_zero);
	b->SetAngularVelocity(0.0f);
	b->SetAwake(true);
}
void Car::ResetRace()
{
	throttle = 0.0f;
	brake = false;
	steer = 0.0f;

	next_checkpoint = 0;
	last_checkpoint = 0;
	checkpoints_passed = 0;
	laps_done = 0;
	lap_start_time = 0.0;
	for (int i = 0; i < NUM_LAPS; ++i)
		lap_times[i] = 0.0;
	finished = false;
	finish_time = 0.0;
	finish_order = 0;
	position = 0;
}
void Car::FixedUpdate(float dt)
{
	// The forces will go here: engine, brakes, drag, friction, steering...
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

void Car::GetPosition(int& x, int& y) const
{
	pbody->GetPosition(x, y);
}

Vector2 Car::GetPositionPixels() const
{
	b2Vec2 p = pbody->body->GetPosition();
	return Vector2{ PIXELS_PER_METER * p.x, PIXELS_PER_METER * p.y };
}

float Car::GetAngle() const
{
	return pbody->GetRotation();
}

float Car::GetSpeed() const
{
	return pbody->body->GetLinearVelocity().Length();
}

float Car::GetForwardSpeed() const
{
	return b2Dot(pbody->body->GetLinearVelocity(), GetForward());
}

b2Vec2 Car::GetForward() const
{
	// The sprite looks up, so the front of the car is local (0, -1)
	return pbody->body->GetWorldVector(b2Vec2(0.0f, -1.0f));
}