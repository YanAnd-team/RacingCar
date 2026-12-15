#include "Globals.h"
#include "Application.h"
#include "ModuleFonts.h"

// Change this to a .ttf in Assets to use a custom font
#define UI_FONT_PATH "Assets/Common/font_press_start_2p.ttf"
#define UI_FONT_SIZE 16

// Spacing between letters, relative to the font size
#define UI_FONT_SPACING 0.0f

ModuleFonts::ModuleFonts(Application* app, bool start_enabled) : Module(app, start_enabled)
{
	font = Font{ 0 };
	custom_font = false;
}

ModuleFonts::~ModuleFonts()
{
}

// Needs the window: add this module after ModuleWindow
bool ModuleFonts::Init()
{
	LOG("Init UI font");

	if (UI_FONT_PATH[0] != '\0' && FileExists(UI_FONT_PATH))
	{
		font = LoadFontEx(UI_FONT_PATH, UI_FONT_SIZE, NULL, 0);
		SetTextureFilter(font.texture, TEXTURE_FILTER_POINT);
		custom_font = true;
	}
	else
	{
		font = GetFontDefault();
		custom_font = false;
	}

	return true;
}

bool ModuleFonts::CleanUp()
{
	LOG("Freeing UI font");

	if (custom_font)
		UnloadFont(font);

	font = Font{ 0 };
	custom_font = false;

	return true;
}

void ModuleFonts::DrawText(const char* text, int x, int y, int size, Color color) const
{
	DrawTextEx(font, text, Vector2{ (float)x, (float)y }, (float)size, size * UI_FONT_SPACING, color);
}

void ModuleFonts::DrawTextCentered(const char* text, int x, int y, int size, Color color) const
{
	DrawText(text, x - MeasureText(text, size) / 2, y, size, color);
}

int ModuleFonts::MeasureText(const char* text, int size) const
{
	return (int)MeasureTextEx(font, text, (float)size, size * UI_FONT_SPACING).x;
}

void ModuleFonts::DrawTextShadow(const char* text, int x, int y, int size, Color color) const
{
	int offset = size / 8;
	DrawText(text, x + offset, y + offset, size, Color{ 24, 20, 37, 255 });
	DrawText(text, x, y, size, color);
}

void ModuleFonts::DrawTextCenteredShadow(const char* text, int x, int y, int size, Color color) const
{
	DrawTextShadow(text, x - MeasureText(text, size) / 2, y, size, color);
}

Font ModuleFonts::GetFont() const
{
	return font;
}
