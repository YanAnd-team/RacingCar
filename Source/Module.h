#pragma once

#include "Globals.h"

class Application;
class PhysBody;

class Module
{
private :
	bool enabled;

public:
	Application* App;

	Module(Application* parent, bool start_enabled = true) : App(parent), enabled(start_enabled)
	{}

	virtual ~Module()
	{}

	bool IsEnabled() const
	{
		return enabled;
	}

	void Enable()
	{
		if(enabled == false)
		{
			enabled = true;
			Start();
		}
	}

	void Disable()
	{
		if(enabled == true)
		{
			enabled = false;
			CleanUp();
		}
	}

	virtual bool Init() 
	{
		return true; 
	}

	virtual bool Start()
	{
		return true;
	}

	virtual update_status PreUpdate()
	{
		return UPDATE_CONTINUE;
	}

	// Called 0..n times per frame, always with the same dt (PHYSICS_DT)
	// Apply forces here: they act on exactly one physics step, whatever the fps
	virtual update_status FixedUpdate(float dt)
	{
		return UPDATE_CONTINUE;
	}

	// Once per frame: input and drawing in world space (inside the camera)
	virtual update_status Update()
	{
		return UPDATE_CONTINUE;
	}

	virtual update_status PostUpdate()
	{
		return UPDATE_CONTINUE;
	}

	// Once per frame, after the world: drawing in screen space (HUD, menus)
	virtual void DrawUI()
	{
	}

	virtual bool CleanUp() 
	{ 
		return true; 
	}

	// Called when a body that has this module as listener collides
	virtual void OnCollision(PhysBody* bodyA, PhysBody* bodyB)
	{
	}
};