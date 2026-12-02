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

// VARIABLES DU JEU
int manche = 1;
int frequence = 125;
int nombreBips = 5;
int compteTours = 0;

// CONDITIONS DU JEU
bool frequenceTrouvee = false;
bool encodeurActif = false;
bool bonneReponse = false;
bool jeuTermine = false;

// CLIGNOTEMENT VERT
Chrono chronoFlash;
int compteFlash = 0;

// ANIMATION FINALE
int couleurPixels = 0;

void setup()
{
    Serial.begin(115200);

    // Bande de pixels
    FastLED.addLeds<WS2812, MES_PIXELS_BROCHE, GRB>(mesPixels, MES_PIXELS_COMPTE);
    FastLED.clear(); //a été ajouté
    FastLED.show(); //a été ajouté

    // Bouton arcade
    bouton.attach(2, INPUT_PULLUP);
    bouton.setPressedState(LOW);
    bouton.interval(10);

    // DEL
    pinMode(3, OUTPUT);
    digitalWrite(3, LOW); //a été ajouté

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

    // CONFIGURATION DES MANCHES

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

    // BOUTON ARCADE
    /*if (bouton.pressed())

    {
        monOsc.sendInt("/rythme", 1);
        digitalWrite(3, HIGH);
    }

    if (bouton.released())

    {
        monOsc.sendInt("/rythme", 0);
        digitalWrite(3, LOW);
    }*/

    // BOUTON ARCADE
    if (bouton.pressed())
    {
        if (frequenceTrouvee == true &&
            encodeurActif == false &&
            bonneReponse == false &&
            jeuTermine == false)
        {
            // ENVOYER LE NOMBRE DE BIPS A UNITY
            monOsc.sendInt("/rythme", nombreBips);

            // ETEINDRE LA DEL DU BOUTON
            digitalWrite(3, LOW);

            // ACTIVER L'ENCODEUR
            encodeurActif = true;

            compteTours = 0;
        }
    }

    // POTENTIOMETRE
    /*if (chronoPot.hasPassed(50))

    {
        chronoPot.restart();

        int valeur = analogRead(A2);

        monOsc.sendInt("/couleur", valeur);
    }*/

    // POTENTIOMETRE
    if (chronoPot.hasPassed(50))
    {
        chronoPot.restart();

        int valeur = analogRead(A2);

        monOsc.sendInt("/frequence", valeur);

        if (frequenceTrouvee == false && jeuTermine == false)
        {
            int distance = abs(valeur - frequence);

            // ROUGE : LOIN DE LA FREQUENCE
            if (distance > 85)
            {
                monOsc.sendInt("/couleur", 0);
                digitalWrite(3, LOW);
            }

            // JAUNE : PROCHE DE LA FREQUENCE
            if (distance <= 85 && distance > 5)
            {
                monOsc.sendInt("/couleur", 1);
                digitalWrite(3, LOW);
            }

            // VERT : FREQUENCE TROUVEE
            if (distance <= 5)
            {
                monOsc.sendInt("/couleur", 2);

                frequenceTrouvee = true;

                // ALLUMER LA DEL DU BOUTON ARCADE
                digitalWrite(3, HIGH);
            }
        }
    }

    // ROTATION DE L'ENCODEUR
    /*int changementEncodeur =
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
    }*/

    // ROTATION DE L'ENCODEUR
    int changementEncodeur = monEncodeur.getEncoderChange();

    if (encodeurActif == true && jeuTermine == false)
    {
        if (changementEncodeur != 0)
        {
            // COMPTER LE NOMBRE DE CRANS
            compteTours = compteTours + abs(changementEncodeur);

            monOsc.sendInt("/enc/rot", changementEncodeur);

            monOsc.sendInt("/tours", compteTours);
        }
    }

    // BOUTON DE L'ENCODEUR
    if (monEncodeur.wasPressed())
    {
        if (encodeurActif == true && jeuTermine == false)
        {
            // BONNE REPONSE
            if (compteTours == nombreBips)
            {
                monOsc.sendInt("/chiffre", compteTours);

                bonneReponse = true;
                encodeurActif = false;

                compteFlash = 0;
                monEtatClignotement = false;

                chronoFlash.restart();
            }

            // MAUVAISE REPONSE
            else
            {
                monOsc.sendInt("/erreur", compteTours);

                // RECOMMENCER LE COMPTEUR
                compteTours = 0;

                monOsc.sendInt("/tours", compteTours);
            }
        }
    }

    /*if (monChronoPixels.hasPassed(1000))
    {
        monChronoPixels.restart();
        monEtatClignotement = !monEtatClignotement;

        if (monEtatClignotement == false)
        {
            for (int i = 0; i < MES_PIXELS_COMPTE; i++)
            {
                mesPixels[i] = CRGB(255, 0, 0); // ROUGE
            }
        }
        else
        {
            for (int i = 0; i < MES_PIXELS_COMPTE; i++)
            {
                mesPixels[i] = CRGB(0, 255, 0); // VERT
            }
        }
        FastLED.show();
    }*/

    // CLIGNOTEMENT VERT APRES UNE BONNE REPONSE
    if (bonneReponse == true)
    {
        if (chronoFlash.hasPassed(120))
        {
            chronoFlash.restart();

            monEtatClignotement = !monEtatClignotement;

            // ALLUMER LES PIXELS EN VERT
            if (monEtatClignotement == true)
            {
                for (int i = 0; i < MES_PIXELS_COMPTE; i++)
                {
                    mesPixels[i] = CRGB(0, 255, 0);
                }
            }

            // ETEINDRE LES PIXELS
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

    // CHANGEMENT DE MANCHE
    if (bonneReponse == true && compteFlash >= 6)
    {
        bonneReponse = false;

        // PASSER A LA PROCHAINE MANCHE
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

        // LES TROIS MANCHES SONT TERMINEES
        else
        {
            jeuTermine = true;

            monOsc.sendInt("/code", 523);

            monChronoPixels.restart();
        }
    }

    // ANIMATION FINALE DE LA BANDE DE PIXELS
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

// RECEPTION OSC
void traiterMessageOsc(MicroOscMessage &message)
{
    if (message.checkOscAddressAndTypeTags("/lumiere", "i"))

    {
        int valeur = message.nextAsInt();

        digitalWrite(3, valeur);
    }
}
