#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModulePhysics.h"
#include "ModuleGame.h"
#include "Car.h"

#include <math.h>
// Max sideways acceleration the tyres can give. If the car needs more, it drifts
#define ROAD_GRIP  22.0f
#define GRASS_GRIP 10.0f
// Multiplies the floor friction of ModulePhysics (road = 1)
#define GRASS_FRICTION 12.0f
// Sideways speed that leaves marks on the floor
#define SKID_SPEED 1.5f
// Engine and brakes
#define ENGINE_ACCEL      8.0f  // forward acceleration with full throttle
#define BRAKE_ACCEL       14.0f
#define REVERSE_ACCEL     5.0f
#define MAX_REVERSE_SPEED 3.0f  // m/s, top speed when going backwards
#define NITRO_ACCEL       9.0f  // extra acceleration while boosting
#define NITRO_TIME        1.2f
#define START_NITRO       2
#define BOOST_PAD_SPEED   4.0f  // m/s added at once by a boost pad
#define BOOST_PAD_TIME    0.5f
#define MAX_NITRO         3

// Air drag: F = -m * DRAG * |v| * v, always against the motion
// Top speed is where the engine and the drag + floor friction are equal:
// ENGINE_ACCEL = DRAG * v^2 + mu * g   ->   v_max = sqrt((ENGINE_ACCEL - mu * g) / DRAG)
// v_max = sqrt((8 - 0.1 * 9.8) / 0.064) = 10.5 m/s (about 523 pixels/s)
#define DRAG 0.064f

// Steering
#define MAX_TURN_RATE   2.8f  // rad/s at full speed
#define FULL_TURN_SPEED 3.0f  // under this speed the car turns less (a stopped car can't turn)
#define STEER_RESPONSE  0.25f // 0..1, how fast the angular velocity goes to the one we want
// Handling check (#13):
// - Top speed is 523 px/s. The screen is 1280 px wide, so crossing it takes 2.4 seconds
// - The car density is 1.0: a 30 x 56 px car (0.6 x 1.12 m) is 0.672 kg.
//   Every force above is multiplied by the mass, so a heavier car drives the same
// - angularDamping is 0: the steering already brings the angular speed back to 0
// - Box2D b2_maxTranslation is 2 m per step (100 px). At 60 Hz that is 6000 px/s,
//   much faster than our 523 px/s, so the speed cap is never reached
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
void Car::Teleport(int x, int y, float angle)
{
	b2Body* b = pbody->body;
	b->SetTransform(b2Vec2(PIXEL_TO_METERS(x), PIXEL_TO_METERS(y)), angle);
	b->SetLinearVelocity(b2Vec2_zero);
	b->SetAngularVelocity(0.0f);
	b->SetAwake(true);
	boost_timer = 0.0f;
	pending_boost = false;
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
	skidding = false;
	on_grass = false;
	skid_counter = 0;
	nitro_charges = START_NITRO;
	boost_timer = 0.0f;
	pending_boost = false;
}
void Car::FixedUpdate(float dt)
{
	b2Body* b = pbody->body;
	float mass = b->GetMass();
	b2Vec2 right = b->GetWorldVector(b2Vec2(1.0f, 0.0f));

	int x, y;
	GetPosition(x, y);
	on_grass = App->scene_intro->IsGrass(x, y);

	float grip = on_grass ? GRASS_GRIP : ROAD_GRIP;
	float floor_friction = on_grass ? GRASS_FRICTION : 1.0f;

	if (boost_timer > 0.0f)
		boost_timer -= dt;

	// Boost pad touched during the last step: impulse forward (J = m * dv)
	if (pending_boost)
	{
		b->ApplyLinearImpulseToCenter(mass * BOOST_PAD_SPEED * GetForward(), true);
		pending_boost = false;
	}

	// 1. Tyres: they roll forward but they don't want to slide sideways.
	// The impulse that removes all the sideways speed: J = -m * v_side
	b2Vec2 velocity = b->GetLinearVelocity();
	float side_speed = b2Dot(velocity, right);
	float side_impulse = -mass * side_speed;
	// The tyres can only push so much in one step. If it's more, the car drifts
	float max_impulse = mass * grip * dt;
	skidding = false;
	if (fabsf(side_impulse) > max_impulse)
	{
		side_impulse = (side_impulse > 0.0f) ? max_impulse : -max_impulse;
		skidding = fabsf(side_speed) > SKID_SPEED;
	}
	b->ApplyLinearImpulseToCenter(side_impulse * right, true);
// 2. Engine: push forward. The acceleration is in m/s^2, we multiply by the mass
// to get a force, so the car feels the same no matter how heavy it is
b2Vec2 forward = b->GetWorldVector(b2Vec2(0.0f, -1.0f));
velocity = b->GetLinearVelocity();
float forward_speed = b2Dot(velocity, forward);

float accel = 0.0f;
if (brake)
{
	// Brakes are stronger than the engine
	if (forward_speed > 0.5f)
		accel = -BRAKE_ACCEL;
	// Stopped or rolling back: keep braking and the car reverses
	else if (forward_speed > -MAX_REVERSE_SPEED)
		accel = -REVERSE_ACCEL;
}
else
{
	accel = ENGINE_ACCEL * throttle;
	if (boost_timer > 0.0f)
		accel += NITRO_ACCEL;
}
b2Vec2 force = mass * accel * forward;

// 3. Air drag: always against the motion, it grows with the square of the speed
float speed = velocity.Length();
force += -mass * DRAG * speed * velocity;
b->ApplyForceToCenter(force, true);
// 4. Floor friction (rolling resistance), it needs the other forces of this step
App->physics->ApplyFriction(pbody, force, floor_friction);
// 5. Steering: we want this angular velocity. Going backwards the steering is inverted, like a real car
float turn = fabsf(forward_speed) / FULL_TURN_SPEED;
if (turn > 1.0f)
turn = 1.0f;
if (forward_speed < 0.0f)
	turn = -turn;

float wanted = steer * MAX_TURN_RATE * turn;
float angular_impulse = b->GetInertia() * (wanted - b->GetAngularVelocity()) * STEER_RESPONSE;
b->ApplyAngularImpulse(angular_impulse, true);
// 6. Marks of the rear tyres when drifting (not every step, it would be too many)
if (skidding && !on_grass)
{
	skid_counter++;
	if (skid_counter % 3 == 0)
	{
		const CarModel& m = car_models[model];
		Vector2 pos = GetPositionPixels();
		float angle = GetAngle() * RADTODEG;
		for (int side = -1; side <= 1; side += 2)
		{
			// back - forward * (half height - 12) + right * (half width - 2) * side
			float wx = pos.x - forward.x * (m.height / 2 - 12) + right.x * (m.width / 2 - 2) * side;
			float wy = pos.y - forward.y * (m.height / 2 - 12) + right.y * (m.width / 2 - 2) * side;
			App->scene_intro->AddSkidmark(wx, wy, angle);
		}
	}
}
}
void Car::Draw() const
{
	Vector2 pos = GetPositionPixels();
	float angle = GetAngle() * RADTODEG;
	const Texture2D& texture = App->scene_intro->car_textures[model];
	// Shadow: the same sprite in black, a bit to the bottom right
	App->renderer->DrawCentered(texture, pos.x + 3.0f, pos.y + 4.0f, angle, Fade(BLACK, 0.35f));

	// Turbo flame behind the car (3 frames animation)
	if (IsBoosting())
	{
		b2Vec2 forward = GetForward();
		float back = car_models[model].height / 2.0f + 10.0f;
		int frame = (int)(GetTime() * 15.0) % 3;
		App->renderer->DrawCenteredFrame(App->scene_intro->turbo_flame, frame, 3, pos.x - forward.x * back, pos.y - forward.y * back, angle);
	}

	App->renderer->DrawCentered(texture, pos.x, pos.y, angle);
}

bool Car::StartNitro()
{
	if (nitro_charges <= 0 || boost_timer > 0.0f)
		return false;

	nitro_charges--;
	boost_timer = NITRO_TIME;
	return true;
}

void Car::HitBoostPad()
{
	// We can't touch the body inside the contact callback, FixedUpdate does it
	pending_boost = true;
	if (boost_timer < BOOST_PAD_TIME)
		boost_timer = BOOST_PAD_TIME;
}

bool Car::AddNitro()
{
	if (nitro_charges >= MAX_NITRO)
		return false;

	nitro_charges++;
	return true;
}

bool Car::IsBoosting() const
{
	return boost_timer > 0.0f;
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