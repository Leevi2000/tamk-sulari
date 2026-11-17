#ifndef SCREEN_H
#define SCREEN_H

#include <Arduino.h>

#define SCREEN_MAX_LINES 16
#define SCREEN_LINE_MAX_LEN 32

struct DisplayLine {
	char text[SCREEN_LINE_MAX_LEN];
	bool isPrintln;
};

class Screen {
	public:
		Screen();
        Screen(int sdaPin, int sclPin);
		void Setup();
		void Print(const char* text);
		void Println(const char* text);
		void Print(const String& text);
		void Println(const String& text);
		void UpdateDisplay();
	private:
		void AddLine(const char* text, bool isPrintln);
		int SDA_PIN;
		int SCL_PIN;
		DisplayLine lines[SCREEN_MAX_LINES];
		uint8_t lineCount;
};

#endif
