# tamk-sulari

## Info:

Project uses Arduino framework with C++ as the language. ESP32 will be the microcontroller.
Make sure to install libraries for ESP32 in Arduino IDE. (CHOOSE ESP32S3 Dev Module) as the board!)

External needed code libraries in use:
```
	<DFRobot_DHT20.h>
	<Adafruit_GFX.h>
	<Adafruit_SSD1306.h>
	<Keypad.h>
```


To use the onboard rgb blinker led, install and include the Adafruit_Neopixel library.

Modules are stored inside `src/` folder as follows:
```
main/
├── src/
│   ├── screen.h
│   ├── screen.cpp
│   └── ...
├── main.ino
└── README.md
```

## VAATIMUKSET ja to do list:
- [x] Työssä on käytetty jotain omaa ja innovatiivista ratkaisua
- [ ] Työssä on käytetty ainakin neljää sisäistä lohkoa, joista
vähintään kahta on käytetty suoraan rekisteriohjauksen
kautta
- [ ] Työssä on käytetty kahta erilaista keskeytyspalvelua
- [ ] Laitteella on jokin tiedonsiirtoyhteys (serial monitoria ei
hyväksytä)
- [x] Työ on kokonaisuudessaan erittäin monipuolisesti ja tarkasti
tehty ja siihen on selkeästi panostettu!
