#include "Globals.h"

#include <stdarg.h>

void log(const char file[], int line, const char* format, ...)
{
	static char tmp_string[4096];
	static va_list  ap;

	// Construct the string from variable arguments
	va_start(ap, format);
	vsprintf_s(tmp_string, 4096, format, ap);
	va_end(ap);

	// Visible in the console window (Debug and Release)
	printf("%s(%d) : %s\n", file, line, tmp_string);
}
