#pragma once

#include "Module.h"

#define MAX_SOUNDS	16
#define MAX_LOOPS	4
#define DEFAULT_MUSIC_FADE_TIME 2.0f

class ModuleAudio : public Module
{
public:

	ModuleAudio(Application* app, bool start_enabled = true);
	~ModuleAudio();

	bool Init() override;
	update_status Update() override;
	bool CleanUp() override;

	// Play a music file
	bool PlayMusic(const char* path, float fade_time = DEFAULT_MUSIC_FADE_TIME);

	// Load a sound in memory. Returns its id for PlayFx (an invalid id if it fails)
	unsigned int LoadFx(const char* path);

	// Play a previously loaded sound
	bool PlayFx(unsigned int fx, int repeat = 0);	
	// Loops (engine, tyres...): they are streamed like the music so they repeat without a gap
	// A Sound played again when it finishes makes a small "click" every loop
	unsigned int LoadLoop(const char* path);
	void PlayLoop(unsigned int id);
	void StopLoop(unsigned int id);
	void SetLoopVolume(unsigned int id, float volume);
	void SetLoopPitch(unsigned int id, float pitch);

private:

	Music music;
	Sound fx[MAX_SOUNDS];
    unsigned int fx_count;
	Music loops[MAX_LOOPS];
	unsigned int loop_count;
};
