#ifndef SCREEN_H
#define SCREEN_H

#include <Arduino.h>

#define SCREEN_MAX_LINES 16
#define SCREEN_LINE_MAX_LEN 32

struct DisplayLine {
	char text[SCREEN_LINE_MAX_LEN];
	bool isPrintln;
	uint8_t textSize; // size active via SetTextSize() when this line was added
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
		void SetTextSize(uint8_t size);

		// How many characters fit in one row at the current text size -
		// for callers that need to wrap text themselves (see below).
		uint8_t CharsPerRow();

		// Greedy word-wrap at maxCharsPerLine, breaking on spaces where
		// possible. A single word longer than maxCharsPerLine is hard-split
		// rather than left to overflow the row.
		void PrintlnWrapped(const char* text, uint8_t maxCharsPerLine);
		void PrintlnWrapped(const String& text, uint8_t maxCharsPerLine);

		// Pads with leading spaces to center text within CharsPerRow() at
		// the current text size. Just prints as-is if text doesn't fit.
		void PrintlnCentered(const char* text);
		void PrintlnCentered(const String& text);

		void UpdateDisplay();
	private:
		void AddLine(const char* text, bool isPrintln);
		int SDA_PIN;
		int SCL_PIN;
		DisplayLine lines[SCREEN_MAX_LINES];
		uint8_t lineCount;
		uint8_t textSize;
};

#endif
