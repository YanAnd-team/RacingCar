#include "Globals.h"
#include "Application.h"
#include "ModuleAudio.h"

#include "raylib.h"

ModuleAudio::ModuleAudio(Application* app, bool start_enabled) : Module(app, start_enabled)
{
	fx_count = 0;
	music = Music{ 0 };
	loop_count = 0;
}

// Destructor
ModuleAudio::~ModuleAudio()
{}

// Called before render is available
bool ModuleAudio::Init()
{
	LOG("Loading Audio Mixer");
	bool ret = true;

    LOG("Loading raylib audio system");

    InitAudioDevice();

	return ret;
}

// Music streams must be fed every frame
update_status ModuleAudio::Update()
{
	if (IsMusicReady(music))
		UpdateMusicStream(music);	
	// The loops are streams too: feed them
	for (unsigned int i = 0; i < loop_count; i++)
	{
		if (IsMusicStreamPlaying(loops[i]))
			UpdateMusicStream(loops[i]);
	}

	return UPDATE_CONTINUE;
}

// Called before quitting
bool ModuleAudio::CleanUp()
{
	LOG("Freeing sound FX, closing Mixer and Audio subsystem");

    // Unload sounds
	for (unsigned int i = 0; i < fx_count; i++)
	{
		UnloadSound(fx[i]);
	}
	fx_count = 0;
	// Unload loops
	for (unsigned int i = 0; i < loop_count; i++)
	{
		StopMusicStream(loops[i]);
		UnloadMusicStream(loops[i]);
	}
	loop_count = 0;
    // Unload music
	if (IsMusicReady(music))
	{
		StopMusicStream(music);
		UnloadMusicStream(music);
		music = Music{ 0 };
	}

    CloseAudioDevice();

	return true;
}

// Play a music file
bool ModuleAudio::PlayMusic(const char* path, float fade_time)
{
	if(IsEnabled() == false)
		return false;

	bool ret = true;
	
	// Free the previous music before loading the new one
	if (IsMusicReady(music))
	{
		StopMusicStream(music);
		UnloadMusicStream(music);
	}

	music = LoadMusicStream(path);

	if (!IsMusicReady(music))
	{
		LOG("Cannot load music: %s", path);
		UnloadMusicStream(music);
		music = Music{ 0 };
		return false;
	}

	PlayMusicStream(music);

	LOG("Successfully playing %s", path);

	return ret;
}

// Load WAV
unsigned int ModuleAudio::LoadFx(const char* path)
{
	if(IsEnabled() == false)
		return 0;

	// An invalid id: PlayFx ignores it
	unsigned int ret = MAX_SOUNDS;

	if (fx_count >= MAX_SOUNDS)
	{
		LOG("Cannot load sound %s: MAX_SOUNDS reached", path);
		return ret;
	}

	Sound sound = LoadSound(path);

	if(sound.stream.buffer == NULL)
	{
		LOG("Cannot load sound: %s", path);
	}
	else
	{
		// The id is the index in fx[]
		ret = fx_count;
		fx[fx_count++] = sound;
	}

	return ret;
}

// Play WAV
bool ModuleAudio::PlayFx(unsigned int id, int repeat)
{
	if (IsEnabled() == false)
	{
		return false;
	}

	bool ret = false;

	if (id < fx_count)
	{
		PlaySound(fx[id]);
		ret = true;
	}

	return ret;
}// Same idea as LoadFx: the id is the index in loops[] (MAX_LOOPS = invalid)
unsigned int ModuleAudio::LoadLoop(const char* path)
{
	if (IsEnabled() == false)
		return MAX_LOOPS;

	unsigned int ret = MAX_LOOPS;

	if (loop_count >= MAX_LOOPS)
	{
		LOG("Cannot load loop %s: MAX_LOOPS reached", path);
		return ret;
	}

	Music loop = LoadMusicStream(path);

	if (!IsMusicReady(loop))
	{
		LOG("Cannot load loop: %s", path);
		UnloadMusicStream(loop);
	}
	else
	{
		loop.looping = true;
		ret = loop_count;
		loops[loop_count++] = loop;
	}

	return ret;
}void ModuleAudio::PlayLoop(unsigned int id)
{
	if (id < loop_count && !IsMusicStreamPlaying(loops[id]))
		PlayMusicStream(loops[id]);
}

void ModuleAudio::StopLoop(unsigned int id)
{
	if (id < loop_count)
		StopMusicStream(loops[id]);
}

void ModuleAudio::SetLoopVolume(unsigned int id, float volume)
{
	if (id < loop_count)
		SetMusicVolume(loops[id], volume);
}

void ModuleAudio::SetLoopPitch(unsigned int id, float pitch)
{
	if (id < loop_count)
		SetMusicPitch(loops[id], pitch);
}