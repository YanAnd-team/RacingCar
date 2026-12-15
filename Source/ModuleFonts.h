#pragma once

#include "Module.h"

// UI font. Uses raylib's default font until a .ttf is added to Assets
class ModuleFonts : public Module
{
public:
	ModuleFonts(Application* app, bool start_enabled = true);
	virtual ~ModuleFonts();

	bool Init() override;
	bool CleanUp() override;

	// Draw text in screen space with the UI font
	void DrawText(const char* text, int x, int y, int size, Color color) const;
	// Same, centred horizontally on x
	void DrawTextCentered(const char* text, int x, int y, int size, Color color) const;
	int MeasureText(const char* text, int size) const;
	void DrawTextShadow(const char* text, int x, int y, int size, Color color) const;
	void DrawTextCenteredShadow(const char* text, int x, int y, int size, Color color) const;

	Font GetFont() const;

private:
	Font font;
	// Only unload a font we loaded ourselves, never the default one
	bool custom_font;
};
