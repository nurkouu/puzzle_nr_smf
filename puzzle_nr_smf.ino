#include <Arduino.h>
#include <Wire.h>
#include <MicroOscSlip.h>
#include <Bounce2.h>
#include <Chrono.h>
#include <M5_Encoder.h>
#include <FastLED.h>

#define MES_PIXELS_BROCHE 9  // BROCHE 9 POUR BANDE PIXELS
#define MES_PIXELS_COMPTE 30 // NOMBRE DE PIXELS

CRGB mesPixels[MES_PIXELS_COMPTE];
Chrono monChronoPixels;
MicroOscSlip<128> monOsc(&Serial);
Bounce2::Button bouton;
Chrono chronoPot;
M5_Encoder monEncodeur;

void traiterMessageOsc(MicroOscMessage &message);
bool monEtatClignotement = false;

void setup()
{
    Serial.begin(115200);

    // Bande de pixels
    FastLED.addLeds<WS2812, MES_PIXELS_BROCHE, GRB>(mesPixels, MES_PIXELS_COMPTE);

    // Bouton arcade
    bouton.attach(2, INPUT_PULLUP);
    bouton.setPressedState(LOW);
    bouton.interval(10);

    // DEL
    pinMode(3, OUTPUT);

    // Potentiometre
    pinMode(A2, INPUT);
    analogReadResolution(10);

    // Encodeur
    Wire.begin();
    monEncodeur.begin();

    chronoPot.restart();
}

void loop()
{
    bouton.update();
    monEncodeur.update();

    monOsc.onOscMessageReceived(traiterMessageOsc);

    // BOUTON ARCADE
    if (bouton.pressed())

    {
        monOsc.sendInt("/rythme", 1);
        digitalWrite(3, HIGH);
    }

    if (bouton.released())

    {
        monOsc.sendInt("/rythme", 0);
        digitalWrite(3, LOW);
    }

    // POTENTIOMETRE
    if (chronoPot.hasPassed(50))

    {
        chronoPot.restart();

        int valeur = analogRead(A2);

        monOsc.sendInt("/couleur", valeur);
    }

    // ROTATION DE L'ENCODEUR
    int changementEncodeur =
        monEncodeur.getEncoderChange();

    if (changementEncodeur != 0)

    {
        monOsc.sendInt("/enc/rot", changementEncodeur);
    }

    // BOUTON DE L'ENCODEUR
    if (monEncodeur.wasPressed())

    {
        monOsc.sendInt("/enc/but", 1);
    }

    if (monEncodeur.wasReleased())

    {
        monOsc.sendInt("/enc/but", 0);
    }



if ( monChronoPixels.hasPassed(1000) ) {
        monChronoPixels.restart();
        monEtatClignotement = !monEtatClignotement;

        if ( monEtatClignotement == false ) {
            for (int i = 0; i < MES_PIXELS_COMPTE; i++) {
                mesPixels[i] = CRGB(255, 0, 0); // ROUGE
            }
        } else {
            for (int i = 0; i < MES_PIXELS_COMPTE; i++) {
                mesPixels[i] = CRGB(0, 255, 0); // VERT
            }
        }
        FastLED.show();
    }


}

// RECEPTION OSC
void traiterMessageOsc(MicroOscMessage &message)
{
    if (message.checkOscAddressAndTypeTags("/lumiere", "i"))

    {
        int valeur = message.nextAsInt();

        digitalWrite(3, valeur);
    }
}
