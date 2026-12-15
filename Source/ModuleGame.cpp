#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModuleGame.h"
#include "ModuleAudio.h"
#include "ModuleFonts.h"
#include "ModulePhysics.h"
#include "ModulePlayer.h"
#include "ModuleAI.h"
#include "TrackData.h"
#include <math.h>

// Seconds of "3, 2, 1" before GO
#define COUNTDOWN_SECONDS 3

// Seconds GO stays on screen once the race has started
#define GO_DISPLAY_TIME 1.0

// Seconds of "FINISH!" before the results screen
#define FINISH_DELAY 2.5

// When the first car finishes, the player has this time to finish too
#define TIME_OUT_SECONDS 40.0

#define PICKUP_RESPAWN_TIME 8.0f
#define PICKUP_HALF_SIZE 20

// UI colours
#define UI_YELLOW Color{ 254, 231, 97, 255 }
#define UI_ORANGE Color{ 247, 118, 34, 255 }
#define UI_RED    Color{ 228, 59, 68, 255 }
#define UI_GREEN  Color{ 99, 199, 77, 255 }
#define UI_DARK   Color{ 24, 20, 37, 255 }
#define UI_GREY   Color{ 192, 203, 220, 255 }

// Seconds the best lap flashes when it is a new record
#define BEST_FLASH_TIME 1.5
// 75.432 -> "01:15.432". Negative = no time yet
static const char* TimeText(double seconds)
{
	if (seconds < 0.0)
		return "--:--.---";

	int minutes = (int)(seconds / 60.0);
	double rest = seconds - minutes * 60.0;
	return TextFormat("%02d:%06.3f", minutes, rest);
}

// Names for the HUD: 1 -> "1st", 2 -> "2nd"...
static const char* PositionText(int position)
{
	if (position == 1) return "1st";
	if (position == 2) return "2nd";
	if (position == 3) return "3rd";
	if (position >= 4) return TextFormat("%dth", position);
	return "-";
}
ModuleGame::ModuleGame(Application* app, bool start_enabled) : Module(app, start_enabled)
{
	state = GameState::TITLE;
	selected_model = 0;
	final_time = 0.0;
	// -1 = no time yet
	best_lap = -1.0;
	best_race = -1.0;
	new_best_lap = false;
	new_best_race = false;
	time_out = false;
	player_won = false;
	finished_count = 0;
	first_finish_time = 0.0;
	player_finished = false;
	countdown_last_beep = -1;
	countdown_fx = 0;
	go_fx = 0;	
	lap_fx = 0;
	pickup_fx = 0;
	boost_fx = 0;
	last_laps_done = 0;
	skidmark_count = 0;
	skidmark_next = 0;
	track_background = Texture2D{ 0 };
	track_foreground = Texture2D{ 0 };
	track_minimap = Texture2D{ 0 };
	track_mask = Image{ 0 };
	turbo_flame = Texture2D{ 0 };
	nitro_texture = Texture2D{ 0 };
	for (int i = 0; i < MAX_PICKUPS; ++i)
		pickups[i] = Pickup{ 0, 0, false, 0.0f };
}

ModuleGame::~ModuleGame()
{
}

// Load assets
bool ModuleGame::Start()
{
	LOG("Loading game assets");

	App->renderer->SetBackgroundColor(Color{ 62, 137, 72, 255 });
	track_background = LoadTexture("Assets/Screens/Gameplay/track_background.png");
	track_foreground = LoadTexture("Assets/Screens/Gameplay/track_foreground.png");
	track_minimap = LoadTexture("Assets/Screens/Gameplay/track_minimap.png");
	// Image (CPU) and not a texture because we read its pixels
	track_mask = LoadImage("Assets/Screens/Gameplay/track_mask.png");
	if (track_mask.data == NULL)
		LOG("Cannot load the track mask!");
	// Load the sprites of the 6 cars
	for (int i = 0; i < NUM_CAR_MODELS; ++i)
		car_textures[i] = LoadTexture(car_models[i].texture_path);
	turbo_flame = LoadTexture("Assets/Sprites/Effects/turbo_flame.png");
	nitro_texture = LoadTexture("Assets/Sprites/Effects/nitro_pickup.png");
	// Icon of the lap counter in the HUD
	lap_icon = LoadTexture("Assets/GUI/lap_icon.png");
	// Countdown sounds: a beep for 3, 2, 1 and another one for GO
	countdown_fx = App->audio->LoadFx("Assets/Audio/Fx/countdown_beep.wav");
	go_fx = App->audio->LoadFx("Assets/Audio/Fx/countdown_go.wav");
	// Lap sound, nitro pickup and boost (pickup and boost will play once #30 and #31 exist)
	lap_fx = App->audio->LoadFx("Assets/Audio/Fx/lap_complete.wav");
	pickup_fx = App->audio->LoadFx("Assets/Audio/Fx/nitro_pickup.wav");
	boost_fx = App->audio->LoadFx("Assets/Audio/Fx/turbo.wav");
	CreateTrackBodies();
	ChangeState(GameState::TITLE);

	return true;
}

void ModuleGame::CreateTrackBodies()
{
	// CreateChain takes the number of ints, not the number of points
	PhysBody* outer = App->physics->CreateChain(0, 0, track_outer_fence, 16);
	outer->type = ColliderType::WALL;
	track_bodies.push_back(outer);

	PhysBody* inner = App->physics->CreateChain(0, 0, track_inner_fence, 18);
	inner->type = ColliderType::WALL;
	track_bodies.push_back(inner);

	for (int i = 0; i < NUM_CHECKPOINTS; ++i)
	{
		PhysBody* line = App->physics->CreateLineSensor(checkpoint_lines[i][0], checkpoint_lines[i][1], checkpoint_lines[i][2], checkpoint_lines[i][3]);
		line->type = ColliderType::CHECKPOINT;
		line->index = i;
		line->listener = this;
		track_bodies.push_back(line);
	}

	// Boost pads (x, y is the top left corner in the data)
	for (int i = 0; i < NUM_BOOST_PADS; ++i)
	{
		int half_w = boost_pads[i][2] / 2;
		int half_h = boost_pads[i][3] / 2;
		PhysBody* pad = App->physics->CreateRectangleSensor(boost_pads[i][0] + half_w, boost_pads[i][1] + half_h, half_w, half_h);
		pad->type = ColliderType::BOOST_PAD;
		pad->index = i;
		pad->listener = this;
		track_bodies.push_back(pad);
	}

	for (int i = 0; i < NUM_PICKUPS && i < MAX_PICKUPS; ++i)
	{
		PhysBody* sensor = App->physics->CreateRectangleSensor(pickup_spots[i][0], pickup_spots[i][1], PICKUP_HALF_SIZE, PICKUP_HALF_SIZE);
		sensor->type = ColliderType::PICKUP;
		sensor->index = i;
		sensor->listener = this;
		track_bodies.push_back(sensor);

		pickups[i].x = pickup_spots[i][0];
		pickups[i].y = pickup_spots[i][1];
		pickups[i].active = true;
		pickups[i].respawn_timer = 0.0f;
	}
}

// Unload assets
bool ModuleGame::CleanUp()
{
	LOG("Unloading game");
	for (PhysBody* body : track_bodies)
		App->physics->DestroyBody(body);
	track_bodies.clear();
	for (int i = 0; i < NUM_CAR_MODELS; ++i)
		UnloadTexture(car_textures[i]);
	UnloadTexture(turbo_flame);
	UnloadTexture(nitro_texture);
	UnloadTexture(lap_icon);
	UnloadTexture(track_background);
	UnloadTexture(track_foreground);
	UnloadTexture(track_minimap);
	UnloadImage(track_mask);
	// Sounds are owned and unloaded by ModuleAudio

	return true;
}

update_status ModuleGame::Update()
{
	switch (state)
	{
	case GameState::TITLE:     UpdateTitle();     break;
	case GameState::COUNTDOWN: UpdateCountdown(); break;
	case GameState::RACE:      UpdateRace();      break;
	case GameState::RESULTS:   UpdateResults();   break;
	}
	DrawTexture(track_background, 0, 0, WHITE);
	// Tyre marks, drawn before the cars so they are under them
	for (int i = 0; i < skidmark_count; ++i)
	{
		const Skidmark& s = skidmarks[i];
		DrawRectanglePro(Rectangle{ s.x, s.y, 5.0f, 4.0f }, Vector2{ 2.5f, 2.0f }, s.angle, Fade(BLACK, 0.4f));
	}

	// Nitro pickups, moving up and down a bit (with a shadow)
	float bounce = sinf((float)GetTime() * 4.0f) * 3.0f;
	for (int i = 0; i < NUM_PICKUPS && i < MAX_PICKUPS; ++i)
	{
		if (!pickups[i].active)
			continue;

		float x = (float)pickups[i].x;
		float y = (float)pickups[i].y;
		App->renderer->DrawCenteredFrame(nitro_texture, 0, 5, x + 3.0f, y + 6.0f, 0.0f, Fade(BLACK, 0.3f), 1.5f);
		App->renderer->DrawCenteredFrame(nitro_texture, 0, 5, x, y + bounce, 0.0f, WHITE, 1.5f);
	}

	return UPDATE_CONTINUE;
}

// After the cars: trees and the bridge are on top of them
update_status ModuleGame::PostUpdate()
{
	// Hidden in debug mode to see all the shapes
	if (!App->physics->IsDebug())
		DrawTexture(track_foreground, 0, 0, WHITE);

	return UPDATE_CONTINUE;
}

void ModuleGame::DrawUI()
{
	switch (state)
	{
	case GameState::TITLE:     DrawTitle();     break;
	case GameState::COUNTDOWN: DrawCountdown(); break;
	case GameState::RACE:      DrawRace();      break;
	case GameState::RESULTS:   DrawResults();   break;
	}
}

// bodyA is always one of our sensors (we are its listener), bodyB the other body
void ModuleGame::OnCollision(PhysBody* bodyA, PhysBody* bodyB)
{
	Car* car = FindCar(bodyB);
	if (car == NULL)
		return;

	switch (bodyA->type)
	{
	case ColliderType::CHECKPOINT:
		CarPassedCheckpoint(car, bodyA->index);
		break;

	case ColliderType::BOOST_PAD:
		if (CarsCanDrive())
		{
			car->HitBoostPad();
			if (car->is_player)
				App->audio->PlayFx(boost_fx);
		}
		break;

	case ColliderType::PICKUP:
	{
		Pickup& pickup = pickups[bodyA->index];
		if (pickup.active && state == GameState::RACE && car->AddNitro())
		{
			pickup.active = false;
			pickup.respawn_timer = PICKUP_RESPAWN_TIME;
			if (car->is_player)
				App->audio->PlayFx(pickup_fx);
		}
	}
	break;

	default:
		break;
	}
}

Car* ModuleGame::GetCar(int index) const
{
	if (index == 0)
		return &App->player->car;

	return &App->ai->cars[index - 1];
}

Car* ModuleGame::FindCar(PhysBody* body) const
{
	for (int i = 0; i < NUM_CARS; ++i)
	{
		Car* car = GetCar(i);
		if (car->pbody == body)
			return car;
	}
	return NULL;
}

// How far a car is in the race: checkpoints passed + a fraction to the next one
float ModuleGame::GetRaceProgress(Car* car) const
{
	// Cars that finished are always first, in the order they crossed the line
	if (car->finished)
		return 1000.0f - car->finish_order;

	int next = car->next_checkpoint;
	int prev = (next + NUM_CHECKPOINTS - 1) % NUM_CHECKPOINTS;

	float prev_x = (checkpoint_lines[prev][0] + checkpoint_lines[prev][2]) / 2.0f;
	float prev_y = (checkpoint_lines[prev][1] + checkpoint_lines[prev][3]) / 2.0f;
	float next_x = (checkpoint_lines[next][0] + checkpoint_lines[next][2]) / 2.0f;
	float next_y = (checkpoint_lines[next][1] + checkpoint_lines[next][3]) / 2.0f;

	Vector2 pos = car->GetPositionPixels();

	float total = sqrtf((next_x - prev_x) * (next_x - prev_x) + (next_y - prev_y) * (next_y - prev_y));
	float left = sqrtf((next_x - pos.x) * (next_x - pos.x) + (next_y - pos.y) * (next_y - pos.y));

	float fraction = 1.0f - left / total;
	if (fraction < 0.0f)
		fraction = 0.0f;
	if (fraction > 0.99f)
		fraction = 0.99f;

	return car->checkpoints_passed + fraction;
}

void ModuleGame::UpdatePositions()
{
	float progress[NUM_CARS];
	for (int i = 0; i < NUM_CARS; ++i)
		progress[i] = GetRaceProgress(GetCar(i));

	for (int i = 0; i < NUM_CARS; ++i)
	{
		int position = 1;
		for (int j = 0; j < NUM_CARS; ++j)
		{
			if (j == i)
				continue;

			if (progress[j] > progress[i] || (progress[j] == progress[i] && j < i))
				position++;
		}
		GetCar(i)->position = position;
	}
}

void ModuleGame::CarPassedCheckpoint(Car* car, int checkpoint)
{
	if (state != GameState::RACE || car->finished)
		return;

	// Only the next one counts (going backwards or skipping a part of the track does nothing)
	if (checkpoint != car->next_checkpoint)
		return;

	car->checkpoints_passed++;
	car->last_checkpoint = checkpoint;
	car->next_checkpoint = (checkpoint + 1) % NUM_CHECKPOINTS;

	// The finish line. The first time is at the start (the grid is behind the line)
	if (checkpoint != 0 || car->checkpoints_passed == 1)
		return;

	double now = race_timer.ReadSec();
	double lap_time = now - car->lap_start_time;

	car->lap_times[car->laps_done] = lap_time;
	car->laps_done++;
	car->lap_start_time = now;

	if (car->is_player && (best_lap < 0.0 || lap_time < best_lap))
	{
		best_lap = lap_time;
		new_best_lap = true;
	}

	if (car->laps_done >= NUM_LAPS)
	{
		car->finished = true;
		car->finish_time = now;
		finished_count++;
		car->finish_order = finished_count;

		if (finished_count == 1)
			first_finish_time = now;

		if (car->is_player)
		{
			player_finished = true;
			finish_timer.Start();
		}
	}
}

void ModuleGame::UpdatePickups(float dt)
{
	for (int i = 0; i < NUM_PICKUPS && i < MAX_PICKUPS; ++i)
	{
		if (pickups[i].active)
			continue;

		pickups[i].respawn_timer -= dt;
		if (pickups[i].respawn_timer <= 0.0f)
			pickups[i].active = true;
	}
}

void ModuleGame::EndRace()
{
	// Final positions: the cars that finished first, then the others by how far they are
	UpdatePositions();

	Car* player = GetCar(0);
	player_won = player->finished && player->position == 1;

	if (player->finished && (best_race < 0.0 || player->finish_time < best_race))
	{
		best_race = player->finish_time;
		new_best_race = true;
	}

	ChangeState(GameState::RESULTS);
}

GameState ModuleGame::GetState() const
{
	return state;
}

bool ModuleGame::IsRacing() const
{
	return state == GameState::RACE;
}

bool ModuleGame::CarsCanDrive() const
{
	return state == GameState::RACE || state == GameState::RESULTS;
}

void ModuleGame::ChangeState(GameState new_state)
{
	state = new_state;
	state_timer.Start();

	switch (state)
	{
	case GameState::TITLE:
		// Car back to the start grid, and the menu music
		App->player->PrepareRace(selected_model);
		App->ai->PrepareRace(selected_model);
		App->audio->PlayMusic("Assets/Audio/Music/menu_theme.mp3");
		break;

	case GameState::COUNTDOWN:
		countdown_last_beep = -1;
		last_laps_done = 0;
		finished_count = 0;
		first_finish_time = 0.0;
		player_finished = false;
		time_out = false;
		player_won = false;
		new_best_lap = false;
		new_best_race = false;
		// Old marks are not from this race
		skidmark_count = 0;
		skidmark_next = 0;
		for (int i = 0; i < NUM_PICKUPS && i < MAX_PICKUPS; ++i)
		{
			pickups[i].active = true;
			pickups[i].respawn_timer = 0.0f;
		}
		App->player->PrepareRace(selected_model);
		App->ai->PrepareRace(selected_model);
		UpdatePositions();
		// Music of the race, starts while the countdown runs (same as the reference project)
		App->audio->PlayMusic("Assets/Audio/Music/race_theme.mp3");
		break;

	case GameState::RACE:
		race_timer.Start();
		break;

	case GameState::RESULTS:
		final_time = race_timer.ReadSec();
		// Won the race = victory music, otherwise back to the menu music
		if (player_won)
			App->audio->PlayMusic("Assets/Audio/Music/victory_theme.mp3");
		else
			App->audio->PlayMusic("Assets/Audio/Music/menu_theme.mp3");
		break;

	default:
		break;
	}
}
void ModuleGame::AddSkidmark(float x, float y, float angle)
{
	// Circular buffer: when it's full we write over the oldest mark
	skidmarks[skidmark_next] = Skidmark{ x, y, angle };
	skidmark_next = (skidmark_next + 1) % MAX_SKIDMARKS;
	if (skidmark_count < MAX_SKIDMARKS)
		skidmark_count++;
}

bool ModuleGame::IsGrass(int x, int y) const
{
	int mask_x = x / TRACK_MASK_SCALE;
	int mask_y = y / TRACK_MASK_SCALE;

	// Outside the image: grass
	if (mask_x < 0 || mask_y < 0 || mask_x >= track_mask.width || mask_y >= track_mask.height)
		return true;

	// Green = grass, black = road
	Color c = GetImageColor(track_mask, mask_x, mask_y);
	return c.g > 128;
}

int ModuleGame::GetRespawnWaypoint(const Car* car) const
{
	// Still before the finish line at the start: the waypoint before the line
	if (car->checkpoints_passed == 0)
		return NUM_WAYPOINTS - 1;

	return checkpoint_respawn_waypoint[car->last_checkpoint];
}

void ModuleGame::RespawnCar(Car* car)
{
	int wp = GetRespawnWaypoint(car);
	int next = (wp + 1) % NUM_WAYPOINTS;

	// Look to the next waypoint. Angle 0 is up, so angle = atan2(dx, -dy)
	float dx = (float)(ai_waypoints[next][0] - ai_waypoints[wp][0]);
	float dy = (float)(ai_waypoints[next][1] - ai_waypoints[wp][1]);
	float angle = atan2f(dx, -dy);

	car->Teleport(ai_waypoints[wp][0], ai_waypoints[wp][1], angle);
}

// States --------------------------------------------------------------

void ModuleGame::UpdateTitle()
{
	// Choose the car with the same keys as the steering
	bool changed = false;
	if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))
	{
		selected_model = (selected_model + NUM_CAR_MODELS - 1) % NUM_CAR_MODELS;
		changed = true;
	}
	if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT))
	{
		selected_model = (selected_model + 1) % NUM_CAR_MODELS;
		changed = true;
	}

	if (changed)
	{
		App->audio->PlayFx(countdown_fx);
		// Put the chosen car on the start grid, the AI takes the other models
		App->player->PrepareRace(selected_model);
		App->ai->PrepareRace(selected_model);
	}

	if (IsKeyPressed(KEY_ENTER))
		ChangeState(GameState::COUNTDOWN);
}

void ModuleGame::UpdateCountdown()
{
	double elapsed = state_timer.ReadSec();

	// 3, 2, 1 and then 0 = GO
		// 3, 2, 1 and then 0 = GO
	int number = COUNTDOWN_SECONDS - (int)elapsed;
	// only 3, 2 and 1 beep, GO has its own sound
	if (number != countdown_last_beep && number > 0)
	{
		countdown_last_beep = number;
		App->audio->PlayFx(countdown_fx);
	}

	if (elapsed >= COUNTDOWN_SECONDS)
	{
		App->audio->PlayFx(go_fx);
		ChangeState(GameState::RACE);
	}
}

void ModuleGame::UpdateRace()
{
	UpdatePositions();
	UpdatePickups(GetFrameTime());

	// Player finished a lap: lap sound (the lap itself is counted by #19)
	int laps = App->player->car.laps_done;
	if (laps > last_laps_done)
		App->audio->PlayFx(lap_fx);
	last_laps_done = laps;

	if (player_finished)
	{
		if (finish_timer.ReadSec() >= FINISH_DELAY)
			EndRace();
	}
	else if (finished_count > 0 && race_timer.ReadSec() - first_finish_time > TIME_OUT_SECONDS)
	{
		// Too slow: the race ends without the player
		time_out = true;
		EndRace();
	}
}

void ModuleGame::UpdateResults()
{
	// The AI keeps driving behind the results
	UpdatePickups(GetFrameTime());

	if (IsKeyPressed(KEY_ENTER))
		ChangeState(GameState::TITLE);
}

// Drawing -------------------------------------------------------------

void ModuleGame::DrawTitle() const
{
	const int cx = SCREEN_WIDTH / 2;

	DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.6f));
	App->fonts->DrawTextCentered(WINDOW_TITLE, cx, 60, 80, YELLOW);

	// The selected car, big and turning a bit
	float angle = sinf((float)state_timer.ReadSec() * 1.5f) * 12.0f;
	Texture2D texture = car_textures[selected_model];
	float scale = 4.0f;
	DrawTexturePro(texture, Rectangle{ 0.0f, 0.0f, (float)texture.width, (float)texture.height },
		Rectangle{ (float)cx, 320.0f, texture.width * scale, texture.height * scale },
		Vector2{ texture.width * scale / 2.0f, texture.height * scale / 2.0f }, angle, WHITE);
	// Name of the car between arrows
	App->fonts->DrawTextCentered(TextFormat("<  %s  >", car_models[selected_model].name), cx, 452, 32, WHITE);
	App->fonts->DrawTextCentered("A / D or LEFT / RIGHT to choose your car", cx, 500, 20, LIGHTGRAY);

	// Blink so the player sees it
	if ((int)(state_timer.ReadSec() * 2.0) % 2 == 0)
		App->fonts->DrawTextCentered("PRESS ENTER TO RACE", cx, 548, 32, ORANGE);
}

void ModuleGame::DrawCountdown() const
{
	DrawHUD();
	int number = COUNTDOWN_SECONDS - (int)state_timer.ReadSec();
	if (number < 1)
		number = 1;

	App->fonts->DrawTextCentered(TextFormat("%d", number), SCREEN_WIDTH / 2, SCREEN_HEIGHT / 3, 140, YELLOW);
}

void ModuleGame::DrawRace() const
{
	DrawHUD();
	if (state_timer.ReadSec() < GO_DISPLAY_TIME)
		App->fonts->DrawTextCentered("GO!", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 3, 140, GREEN);

	if (player_finished)
		App->fonts->DrawTextCenteredShadow("FINISH!", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 3, 96, YELLOW);
	else if (finished_count > 0)
	{
		double left = TIME_OUT_SECONDS - (race_timer.ReadSec() - first_finish_time);
		App->fonts->DrawTextCenteredShadow(TextFormat("HURRY UP! %d", (int)left + 1), SCREEN_WIDTH / 2, 100, 32, RED);
	}
}

void ModuleGame::DrawResults() const
{
	const int cx = SCREEN_WIDTH / 2;

	Car* player = &App->player->car;

	DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(UI_DARK, 0.7f));

	if (player_won)
		App->fonts->DrawTextCenteredShadow("YOU WIN!", cx, 48, 80, UI_YELLOW);
	else
		App->fonts->DrawTextCenteredShadow("YOU LOSE", cx, 48, 80, UI_RED);

	if (time_out)
		App->fonts->DrawTextCenteredShadow("TIME OUT - you didn't finish", cx, 144, 16, UI_GREY);
	else
		App->fonts->DrawTextCenteredShadow(TextFormat("POSITION %d/%d", player->position, NUM_CARS), cx, 140, 32, WHITE);

	// Ranking, sorted by position
	int y = 210;
	for (int pos = 1; pos <= NUM_CARS; ++pos)
	{
		for (int i = 0; i < NUM_CARS; ++i)
		{
			Car* car = GetCar(i);
			if (car->position != pos)
				continue;

			Color color = car->is_player ? UI_YELLOW : WHITE;
			const char* time = car->finished ? TimeText(car->finish_time) : "DNF";
			App->fonts->DrawTextShadow(TextFormat("%d.", pos), 300, y, 32, color);
			App->fonts->DrawTextShadow(car->name, 380, y, 32, color);
			App->fonts->DrawTextShadow(time, 980 - App->fonts->MeasureText(time, 32), y, 32, color);
			y += 44;
		}
	}

	// Left column: lap times of the player. Right column: best times of the session
	y += 16;
	for (int i = 0; i < player->laps_done; ++i)
		App->fonts->DrawTextShadow(TextFormat("LAP %d   %s", i + 1, TimeText(player->lap_times[i])), 380, y + i * 24, 16, UI_GREY);

	App->fonts->DrawTextShadow(TextFormat("BEST LAP  %s", TimeText(best_lap)), 700, y, 16, UI_YELLOW);
	App->fonts->DrawTextShadow(TextFormat("BEST RACE %s", TimeText(best_race)), 700, y + 24, 16, UI_YELLOW);
	if (new_best_lap)
		App->fonts->DrawTextShadow("NEW BEST LAP!", 700, y + 48, 16, UI_GREEN);
	if (new_best_race)
		App->fonts->DrawTextShadow("NEW BEST RACE!", 700, y + 72, 16, UI_GREEN);

	if ((int)(state_timer.ReadSec() * 2.0) % 2 == 0)
		App->fonts->DrawTextCenteredShadow("PRESS ENTER TO CONTINUE", cx, SCREEN_HEIGHT - 72, 32, UI_ORANGE);
}
void ModuleGame::DrawHUD() const
{
	Car* player = &App->player->car;

	// Top left: lap icon and lap counter
	DrawTexturePro(lap_icon, Rectangle{ 0.0f, 0.0f, (float)lap_icon.width, (float)lap_icon.height },
		Rectangle{ 16.0f, 14.0f, lap_icon.width * 2.0f, lap_icon.height * 2.0f }, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);

	int lap = player->laps_done + 1;
	if (lap > NUM_LAPS)
		lap = NUM_LAPS;
	App->fonts->DrawText(TextFormat("LAP %d/%d", lap, NUM_LAPS), 64, 20, 32, WHITE);

	// Position in the race
	App->fonts->DrawText("POS", 16, 72, 16, LIGHTGRAY);
	App->fonts->DrawText(PositionText(player->position), 72, 64, 48, YELLOW);
	// Top right: race time, time of this lap and best lap
	double race_time = 0.0;
	if (state == GameState::RACE)
		race_time = race_timer.ReadSec();
	double lap_time = race_time - player->lap_start_time;
	if (player->finished)
		lap_time = 0.0;

	const char* time_text = TextFormat("TIME  %s", TimeText(race_time));
	App->fonts->DrawText(time_text, SCREEN_WIDTH - 16 - App->fonts->MeasureText(time_text, 32), 20, 32, WHITE);

	const char* lap_text = TextFormat("LAP   %s", TimeText(lap_time));
	App->fonts->DrawText(lap_text, SCREEN_WIDTH - 16 - App->fonts->MeasureText(lap_text, 16), 64, 16, WHITE);

	// The last lap was faster than all the ones before: flash the best time
	Color best_color = YELLOW;
	if (player->laps_done > 0 && race_time - player->lap_start_time < BEST_FLASH_TIME)
	{
		bool new_best = player->lap_times[player->laps_done - 1] == best_lap;
		if (new_best && ((int)((race_time - player->lap_start_time) * 8.0) % 2 == 0))
			best_color = ORANGE;
	}

	const char* best_text = TextFormat("BEST  %s", TimeText(best_lap));
	App->fonts->DrawText(best_text, SCREEN_WIDTH - 16 - App->fonts->MeasureText(best_text, 16), 88, 16, best_color);

	// Every lap done so far
	for (int i = 0; i < player->laps_done && i < NUM_LAPS; ++i)
	{
		const char* lap_row = TextFormat("L%d  %s", i + 1, TimeText(player->lap_times[i]));
		App->fonts->DrawText(lap_row, SCREEN_WIDTH - 16 - App->fonts->MeasureText(lap_row, 16), 120 + i * 24, 16, LIGHTGRAY);
	}

	// Bottom right: minimap
	DrawMinimap(SCREEN_WIDTH - track_minimap.width - 16, SCREEN_HEIGHT - track_minimap.height - 16);
}

void ModuleGame::DrawMinimap(int x, int y) const
{
	DrawRectangle(x - 4, y - 4, track_minimap.width + 8, track_minimap.height + 8, UI_DARK);
	DrawTexture(track_minimap, x, y, WHITE);

	// AI cars first so the player dot is on top
	for (int i = NUM_CARS - 1; i >= 0; --i)
	{
		Car* car = GetCar(i);
		Vector2 pos = car->GetPositionPixels();
		int px = x + (int)pos.x / TRACK_MINIMAP_SCALE;
		int py = y + (int)pos.y / TRACK_MINIMAP_SCALE;

		if (car->is_player)
		{
			DrawCircle(px, py, 5.0f, UI_DARK);
			DrawCircle(px, py, 4.0f, UI_YELLOW);
		}
		else
		{
			DrawCircle(px, py, 4.0f, UI_DARK);
			DrawCircle(px, py, 3.0f, UI_RED);
		}
	}
}
