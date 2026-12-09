# tamk-sulari

## Info:

Project uses Arduino framework with C++ as the language. ESP32 will be the microcontroller.
Make sure to install libraries for ESP32 in Arduino IDE. (CHOOSE ESP32S3 Dev Module) as the board!)

### How to install ESP32 library: 
File > Preferences
Add "https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json"
to additional boards manager url. Then restart arduino ide.
Then to install esp32 library, go to Tools > Board > Board Manager

Find esp32by Espressif Systems and install. Now you should have ESP32 S3 Dev Module as a selectable board. Use ACM0 for uploading (tty caused problems of sometimes not flashing)

### External needed code libraries in use:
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

## VAATIMUKSET 5 arvosanaan:
- [x] Työssä on käytetty jotain omaa ja innovatiivista ratkaisua
- [x] Työssä on käytetty ainakin neljää sisäistä lohkoa, joista
vähintään kahta on käytetty suoraan rekisteriohjauksen
kautta
  - I2C (Wire: screen + DHT20), ADC (MQ3), WiFi, UART (Serial) - olemassa olevat lohkot
  - UART0 (directuart.cpp) ja Timer Group / TIMG0 (led.cpp) - lisätyt, rekisteriohjatut lohkot
- [x] Työssä on käytetty kahta erilaista keskeytyspalvelua
  - GPIO pin-change interrupt (maintenance.cpp: huoltokytkin)
  - Timer Group -keskeytys (led.cpp: ledin vilkutus)
- [x] Laitteella on jokin tiedonsiirtoyhteys (serial monitoria ei
hyväksytä)
- [x] Työ on kokonaisuudessaan erittäin monipuolisesti ja tarkasti
tehty ja siihen on selkeästi panostettu!

### komponenttien konffaus to do list
- [x] laitteen käynnistys
- [x] näppäimistön toiminta vanhan näppäinpuhelimen tavoin (Leevi)
- [x] leaderboardin näyttäminen lokaalisti
- [x] verkkoyhteyden toimivuus ja wifi tietojen tallennus
- [x] datan lähetys ja tallennus palvelimelle
- [x] webpalvelimen säätö ja hienoksi tekeminen UI jne
- [x] mq-3 ja lämpötilasensorin käyttölogiikka (Leevi)
- [x] buzzer konffaus ja musiikit eri toiminnoissa
- [x] joku ledi?
- [x] OLED-näytön toiminta (Leevi)
- [x] maintenance mode
- [x] virransäästö ja patterit jne
- [x] yllä olevien YHDISTÄMINEN
- [x] testaus ja toimivuus
- [ ] dokumentointi ja esittely

