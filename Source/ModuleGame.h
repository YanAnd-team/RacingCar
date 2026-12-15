#pragma once

#include "Globals.h"
#include "Module.h"
#include "Timer.h"
#include "Car.h"

#include <vector>

class PhysBody;

// Flow of a race: TITLE -> COUNTDOWN -> RACE -> RESULTS -> TITLE
enum class GameState
{
	TITLE,
	COUNTDOWN,
	RACE,
	RESULTS
};
// Old marks are replaced by the new ones
#define MAX_SKIDMARKS 800

// One tyre mark: where it is and how the car was turned when it was made
struct Skidmark
{
	float x;
	float y;
	float angle;
};

// Size of the pickups array (the track has NUM_PICKUPS, see TrackData.h)
#define MAX_PICKUPS 8

// Nitro bottle on the track. It comes back some seconds after somebody takes it
struct Pickup
{
	int x;
	int y;
	bool active;
	float respawn_timer;
};

class ModuleGame : public Module
{
public:
	ModuleGame(Application* app, bool start_enabled = true);
	~ModuleGame();

	bool Start() override;
	update_status Update() override;
	update_status PostUpdate() override;
	void DrawUI() override;
	bool CleanUp() override;

	void OnCollision(PhysBody* bodyA, PhysBody* bodyB) override;

	GameState GetState() const;
	// Cars only accept input while racing
	bool IsRacing() const;
	// Engines work during the race and in the results screen (the AI keeps driving)
	bool CarsCanDrive() const;
	// Leaves a tyre mark on the floor (the cars call it when they drift)
	void AddSkidmark(float x, float y, float angle);
	// Reads the mask of the track: true if (x, y) in pixels is grass
	bool IsGrass(int x, int y) const;
	// Puts a car after the last checkpoint it passed, looking to the next waypoint
	void RespawnCar(Car* car);
	// Returns the waypoint where a car respawns (the AI needs it to continue from there)
	int GetRespawnWaypoint(const Car* car) const;
	// 0 is the player, 1..NUM_AI_CARS the AI
	Car* GetCar(int index) const;
	// The cars use these textures to draw themselves
	Texture2D car_textures[NUM_CAR_MODELS];
	Texture2D turbo_flame;
private:

	void ChangeState(GameState new_state);
	void CreateTrackBodies();
	Car* FindCar(PhysBody* body) const;
	void CarPassedCheckpoint(Car* car, int checkpoint);
	float GetRaceProgress(Car* car) const;
	void UpdatePositions();
	void EndRace();
	void UpdatePickups(float dt);

	void UpdateTitle();
	void UpdateCountdown();
	void UpdateRace();
	void UpdateResults();

	void DrawTitle() const;
	void DrawCountdown() const;
	void DrawRace() const;
	void DrawResults() const;
	void DrawHUD() const;
	void DrawMinimap(int x, int y) const;

private:

	GameState state;
	// Model of the car chosen on the title screen (0 = first one)
	int selected_model;
	// Time since the current state started
	Timer state_timer;
	// Time of the whole race, starts at GO
	Timer race_timer;
	double final_time;
	// Best lap of this session (no save file: it is lost when the game is closed)
	double best_lap;
	double best_race;
	// Records beaten in the last race (shown in the results)
	bool new_best_lap;
	bool new_best_race;
	// The race ended because the player was too slow
	bool time_out;
	bool player_won;
	// How many cars crossed the finish line
	int finished_count;
	double first_finish_time;
	// The player crossed the line: we wait a bit before the results
	bool player_finished;
	Timer finish_timer;
	// Tyre marks of drifting cars: circular buffer, the newest overwrites the oldest
	Skidmark skidmarks[MAX_SKIDMARKS];
	int skidmark_count;
	int skidmark_next;
	// Last countdown number that played its sound: 3, 2, 1, 0 = GO
	int countdown_last_beep;	
	// Laps the player had in the last frame, to notice a new lap
	int last_laps_done;
	// Icon of the lap counter in the HUD
	Texture2D lap_icon;
	Texture2D track_background;
	Texture2D track_foreground;
	Texture2D track_minimap;
	Image track_mask;
	std::vector<PhysBody*> track_bodies;
	Pickup pickups[MAX_PICKUPS];
	Texture2D nitro_texture;

	uint32 countdown_fx;
	// Sound of the GO at the end of the countdown
    uint32 go_fx;
	// Sound when the player finishes a lap
	uint32 lap_fx;
	// Sounds of the nitro bottle and the boost (played when #30 and #31 exist)
	uint32 pickup_fx;
	uint32 boost_fx;
};
