# 1 "C:\\Users\\2396410\\AppData\\Local\\Temp\\tmpmsgcyv86"
#include <Arduino.h>
# 1 "C:/Users/2396410/Documents/Github-nr/puzzle_nr_smf/puzzle_nr_smf.ino"
#include <Arduino.h>
#include <Wire.h>
#include <MicroOscSlip.h>
#include <Bounce2.h>
#include <Chrono.h>
#include <M5_Encoder.h>
#include <FastLED.h>

#define MES_PIXELS_BROCHE 9
#define MES_PIXELS_COMPTE 30

CRGB mesPixels[MES_PIXELS_COMPTE];
Chrono monChronoPixels;
MicroOscSlip<128> monOsc(&Serial);
Bounce2::Button bouton;
Chrono chronoPot;
M5_Encoder monEncodeur;

void traiterMessageOsc(MicroOscMessage &message);
bool monEtatClignotement = false;


int manche = 1;
int frequence = 125;
int nombreBips = 5;
int compteTours = 0;


bool frequenceTrouvee = false;
bool encodeurActif = false;
bool bonneReponse = false;
bool jeuTermine = false;


Chrono chronoFlash;
int compteFlash = 0;


int couleurPixels = 0;
void setup();
void loop();
#line 41 "C:/Users/2396410/Documents/Github-nr/puzzle_nr_smf/puzzle_nr_smf.ino"
void setup()
{
    Serial.begin(115200);


    FastLED.addLeds<WS2812, MES_PIXELS_BROCHE, GRB>(mesPixels, MES_PIXELS_COMPTE);
    FastLED.clear();
    FastLED.show();


    bouton.attach(2, INPUT_PULLUP);
    bouton.setPressedState(LOW);
    bouton.interval(10);


    pinMode(3, OUTPUT);
    digitalWrite(3, LOW);


    pinMode(A2, INPUT);
    analogReadResolution(10);


    Wire.begin();
    monEncodeur.begin();

    chronoPot.restart();
}

void loop()
{
    bouton.update();
    monEncodeur.update();

    monOsc.onOscMessageReceived(traiterMessageOsc);



    if (manche == 1)
    {
        frequence = 125;
        nombreBips = 5;
    }

    if (manche == 2)
    {
        frequence = 927;
        nombreBips = 2;
    }

    if (manche == 3)
    {
        frequence = 455;
        nombreBips = 3;
    }
# 113 "C:/Users/2396410/Documents/Github-nr/puzzle_nr_smf/puzzle_nr_smf.ino"
    if (bouton.pressed())
    {
        if (frequenceTrouvee == true &&
            encodeurActif == false &&
            bonneReponse == false &&
            jeuTermine == false)
        {

            monOsc.sendInt("/rythme", nombreBips);


            digitalWrite(3, LOW);


            encodeurActif = true;

            compteTours = 0;
        }
    }
# 145 "C:/Users/2396410/Documents/Github-nr/puzzle_nr_smf/puzzle_nr_smf.ino"
    if (chronoPot.hasPassed(50))
    {
        chronoPot.restart();

        int valeur = analogRead(A2);

        monOsc.sendInt("/frequence", valeur);

        if (frequenceTrouvee == false && jeuTermine == false)
        {
            int distance = abs(valeur - frequence);


            if (distance > 85)
            {
                monOsc.sendInt("/couleur", 0);
                digitalWrite(3, LOW);
            }


            if (distance <= 85 && distance > 5)
            {
                monOsc.sendInt("/couleur", 1);
                digitalWrite(3, LOW);
            }


            if (distance <= 5)
            {
                monOsc.sendInt("/couleur", 2);

                frequenceTrouvee = true;


                digitalWrite(3, HIGH);
            }
        }
    }
# 208 "C:/Users/2396410/Documents/Github-nr/puzzle_nr_smf/puzzle_nr_smf.ino"
    int changementEncodeur = monEncodeur.getEncoderChange();

    if (encodeurActif == true && jeuTermine == false)
    {
        if (changementEncodeur != 0)
        {

            compteTours = compteTours + abs(changementEncodeur);

            monOsc.sendInt("/enc/rot", changementEncodeur);

            monOsc.sendInt("/tours", compteTours);
        }
    }


    if (monEncodeur.wasPressed())
    {
        if (encodeurActif == true && jeuTermine == false)
        {

            if (compteTours == nombreBips)
            {
                monOsc.sendInt("/chiffre", compteTours);

                bonneReponse = true;
                encodeurActif = false;

                compteFlash = 0;
                monEtatClignotement = false;

                chronoFlash.restart();
            }


            else
            {
                monOsc.sendInt("/erreur", compteTours);


                compteTours = 0;

                monOsc.sendInt("/tours", compteTours);
            }
        }
    }
# 278 "C:/Users/2396410/Documents/Github-nr/puzzle_nr_smf/puzzle_nr_smf.ino"
    if (bonneReponse == true)
    {
        if (chronoFlash.hasPassed(120))
        {
            chronoFlash.restart();

            monEtatClignotement = !monEtatClignotement;


            if (monEtatClignotement == true)
            {
                for (int i = 0; i < MES_PIXELS_COMPTE; i++)
                {
                    mesPixels[i] = CRGB(0, 255, 0);
                }
            }


            else
            {
                for (int i = 0; i < MES_PIXELS_COMPTE; i++)
                {
                    mesPixels[i] = CRGB(0, 0, 0);
                }
            }

            FastLED.show();

            compteFlash++;
        }
    }


    if (bonneReponse == true && compteFlash >= 6)
    {
        bonneReponse = false;


        if (manche < 3)
        {
            manche++;

            frequenceTrouvee = false;
            encodeurActif = false;

            compteTours = 0;
            compteFlash = 0;

            digitalWrite(3, LOW);

            monOsc.sendInt("/etape", manche);
            monOsc.sendInt("/tours", 0);
        }


        else
        {
            jeuTermine = true;

            monOsc.sendInt("/code", 523);

            monChronoPixels.restart();
        }
    }


    if (jeuTermine == true)
    {
        if (monChronoPixels.hasPassed(50))
        {
            monChronoPixels.restart();

            for (int i = 0; i < MES_PIXELS_COMPTE; i++)
            {
                mesPixels[i] = CHSV(
                    couleurPixels + i * 10,
                    255,
                    255);
            }

            FastLED.show();

            couleurPixels++;

            if (couleurPixels > 255)
            {
                couleurPixels = 0;
            }
        }
    }
}


void traiterMessageOsc(MicroOscMessage &message)
{
    if (message.checkOscAddressAndTypeTags("/lumiere", "i"))

    {
        int valeur = message.nextAsInt();

        digitalWrite(3, valeur);
    }
}