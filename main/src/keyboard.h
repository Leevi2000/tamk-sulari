#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <Arduino.h>

class Keyboard {
	public:
		Keyboard();
		void Setup();
		void Update();
		char GetCharacter(bool &confirmed);

		// True while a cycling key (2-9, 0) is mid multi-tap and not yet
		// committed - GetCharacter() returns that in-progress preview
		// character in this case ('*'/'#' don't cycle, so this is always
		// false for them - they commit instantly).
		bool HasPendingPreview();
};

#endif
