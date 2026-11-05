#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <Arduino.h>

class Keyboard {
	public:
		Keyboard();
		void Setup();
		void Update();
		char GetCharacter(bool &confirmed);
};

#endif
