#include "pitches.h"

#define BUZZER_PIN 12


//notet
int melody[] = {
  REST, NOTE_D4,
  NOTE_G4, NOTE_AS4, NOTE_A4,
  NOTE_G4, NOTE_D5,
  NOTE_C5,
  NOTE_A4,
  NOTE_G4, NOTE_AS4, NOTE_A4,
  NOTE_F4, NOTE_GS4,
  NOTE_D4,
  NOTE_D4,

  NOTE_G4, NOTE_AS4, NOTE_A4,
  NOTE_G4, NOTE_D5,
  NOTE_F5, NOTE_E5,
  NOTE_DS5, NOTE_B4,
  NOTE_DS5, NOTE_D5, NOTE_CS5,
  NOTE_CS4, NOTE_B4,
  NOTE_G4,
  NOTE_AS4,

  NOTE_D5, NOTE_AS4,
  NOTE_D5, NOTE_AS4,
  NOTE_DS5, NOTE_D5,
  NOTE_CS5, NOTE_A4,
  NOTE_AS4, NOTE_D5, NOTE_CS5,
  NOTE_CS4, NOTE_D4,
  NOTE_D5,
  REST, NOTE_AS4,

  NOTE_D5, NOTE_AS4,
  NOTE_D5, NOTE_AS4,
  NOTE_F5, NOTE_E5,
  NOTE_DS5, NOTE_B4,
  NOTE_DS5, NOTE_D5, NOTE_CS5,
  NOTE_CS4, NOTE_AS4,
  NOTE_G4
};
 //Miten isot välit
int durations[] = {
  2, 4,
  4, 8, 4,
  2, 4,
  2,
  2,
  4, 8, 4,
  2, 4,
  1,
  4,

  4, 8, 4,
  2, 4,
  2, 4,
  2, 4,
  4, 8, 4,
  2, 4,
  1,
  4,

  2, 4,
  2, 4,
  2, 4,
  2, 4,
  4, 8, 4,
  2, 4,
  1,
  4, 4,

  2, 4,
  2, 4,
  2, 4,
  2, 4,
  4, 8, 4,
  2, 4,
  1
};


// Muuntaa sävelet 2000–4000 Hz:n alueelle
int convertFrequency(int frequency) {
  if (frequency == REST) {
    return 0;
  }

  while (frequency < 2000) {
    frequency *= 2;
  }

  return frequency;
}

// nappiaani funktio jota voi kutsua ainakun näppäimistöä painaa.
//aina kutsuttava convertFrequency funktiota, että hz muuttuu oikeankokoisiksi. 
void nappiaani() {
tone(BUZZER_PIN, convertFrequency(NOTE_A4)); // kutsuttu.
  delay(200);
  noTone(BUZZER_PIN);
}

// funktio jolla saa voidaan soittaa ylempi melody.
void playMelody() {
  int size = sizeof(melody) / sizeof(melody[0]);

  for (int note = 0; note < size; note++) {
    int duration = 1000 / durations[note];
    int frequency = convertFrequency(melody[note]);

    if (frequency > 0) {
      tone(BUZZER_PIN, frequency, duration);
    } else {
      noTone(BUZZER_PIN);
    }

    delay(duration * 1.30);
    noTone(BUZZER_PIN);
  }
}

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);

  playMelody(); // mitä soittaa kun käynnistyy. 
  nappiaani();
}

void loop() {
}



/*

vaihtaa vain melodyn_nimi kohtiin oman soundin nimi. 

 void playMelody() {
  int size = sizeof(MELODYN_NIMI) / sizeof(MELODYN_NIMI[0]);

  for (int i = 0; i < size; i++) {
    int duration = 1000 / OMA_DURATIONS_KOHTA[i];
    int frequency = convertFrequency(MELODYN_NIMI[i]);

    if (frequency > 0) {
      tone(BUZZER_PIN, frequency, duration);
    } else {
      noTone(BUZZER_PIN);
    }

    delay(duration * 1.30);
    noTone(BUZZER_PIN);
  }
}
 */
