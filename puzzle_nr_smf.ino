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
 
// GESTION DES BIPS
Chrono chronoBips;
 
int bipsRestants = 0;
 
bool bipActif = false;
bool sequenceBips = false;
 
int dureeBip = 200;
int pauseBip = 150;
 
void traiterMessageOsc(MicroOscMessage &message);
void recommencerJeu();
 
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
    FastLED.addLeds<WS2812, MES_PIXELS_BROCHE, GRB>(
        mesPixels, MES_PIXELS_COMPTE);
 
    FastLED.clear();
    FastLED.show();
 
    // Bouton arcade
    bouton.attach(2, INPUT_PULLUP);
    bouton.setPressedState(LOW);
    bouton.interval(10);
 
    // DEL
    pinMode(3, OUTPUT);
    digitalWrite(3, LOW);
 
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
    if (bouton.pressed())
    {
        if (frequenceTrouvee == true &&
            bonneReponse == false &&
            jeuTermine == false &&
            sequenceBips == false)
        {
            // ENVOYER LE NOMBRE DE BIPS A UNITY
            monOsc.sendInt("/rythme", nombreBips);
 
            // DEMARRER LES BIPS POUR PURE DATA
            bipsRestants = nombreBips;
            sequenceBips = true;
            bipActif = true;
 
            monOsc.sendInt("/bip", 1);
 
            chronoBips.restart();
 
            // ACTIVER L'ENCODEUR SEULEMENT LA PREMIERE FOIS
            if (encodeurActif == false)
            {
                encodeurActif = true;
 
                compteTours = 0;
 
                monOsc.sendInt("/tours", 0);
                monOsc.sendInt("/etat", 2);
            }
        }
    }
 
    // SEQUENCE DES BIPS POUR PURE DATA
    if (sequenceBips == true)
    {
        if (bipActif == true)
        {
            if (chronoBips.hasPassed(dureeBip))
            {
                chronoBips.restart();
 
                monOsc.sendInt("/bip", 0);
 
                bipActif = false;
                bipsRestants--;
 
                if (bipsRestants <= 0)
                {
                    sequenceBips = false;
                }
            }
        }
        else
        {
            if (chronoBips.hasPassed(pauseBip))
            {
                chronoBips.restart();
 
                monOsc.sendInt("/bip", 1);
 
                bipActif = true;
            }
        }
    }
 
    // POTENTIOMETRE
    if (chronoPot.hasPassed(50))
    {
        chronoPot.restart();
 
        int valeur = analogRead(A2);
 
        monOsc.sendInt("/frequence", valeur);
        monOsc.sendInt("/etape", manche);
 
        // Verifier la frequence tant que le bouton arcade n'est pas presse
        if (encodeurActif == false && bonneReponse == false && jeuTermine == false)
        {
            int distance = abs(valeur - frequence);
            frequenceTrouvee = (distance <= 5);
 
            if (distance > 85)
            {
                monOsc.sendInt("/couleur", 0);
            }
            else if (distance > 5)
            {
                monOsc.sendInt("/couleur", 1);
            }
            else
            {
                monOsc.sendInt("/couleur", 2);
            }
        }
        else if (frequenceTrouvee == true && jeuTermine == false)
        {
            monOsc.sendInt("/couleur", 2);
        }
    }
 
    // ROTATION DE L'ENCODEUR
    int changementEncodeur = monEncodeur.getEncoderChange();
 
    // TESTER LA VALEUR DE L'ENCODEUR
    if (changementEncodeur != 0)
    {
        monOsc.sendInt("/debug/encodeur", changementEncodeur);
    }
 
    // COMPTER LES CRANS
    if (encodeurActif == true && jeuTermine == false)
    {
        if (changementEncodeur == 1 || changementEncodeur == -1)
        {
            compteTours++;
 
            monOsc.sendInt("/tours", compteTours);
        }
    }
 
    // BOUTON DE L'ENCODEUR
    if (monEncodeur.wasPressed())
    {
 
        monOsc.sendInt("/debug/encodeurBouton", 1);
 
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
                    mesPixels[i] = CRGB(255, 0, 0);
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
 
            monOsc.sendInt("/etape", manche);
            monOsc.sendInt("/tours", 0);
            monOsc.sendInt("/couleur", 0);
            monOsc.sendInt("/etat", 0);
        }
 
        // LES TROIS MANCHES SONT TERMINEES
        else
        {
            jeuTermine = true;
            encodeurActif = false;
            frequenceTrouvee = false;
 
            monOsc.sendInt("/code", 523);
            monOsc.sendInt("/etat", 4);
 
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
    // GESTION DE LA DEL DU BOUTON ARCADE
    if (frequenceTrouvee == true &&
        encodeurActif == false &&
        bonneReponse == false &&
        jeuTermine == false)
    {
        digitalWrite(3, HIGH);
    }
    else
    {
        digitalWrite(3, LOW);
    }
}
 
// RECOMMENCER LA PARTIE
void recommencerJeu()
{
    // Reinitialiser les variables du jeu
    manche = 1;
    frequence = 125;
    nombreBips = 5;
    compteTours = 0;
 
    // Reinitialiser les conditions
    frequenceTrouvee = false;
    encodeurActif = false;
    bonneReponse = false;
    jeuTermine = false;
 
    // Reinitialiser les bips
    bipsRestants = 0;
    bipActif = false;
    sequenceBips = false;
 
    // Reinitialiser le clignotement
    compteFlash = 0;
    monEtatClignotement = false;
    couleurPixels = 0;
 
    // Eteindre la DEL du bouton
    digitalWrite(3, LOW);
 
    // Eteindre la bande de pixels
    FastLED.clear();
    FastLED.show();
 
    // Reinitialiser les chronometres
    chronoPot.restart();
    chronoBips.restart();
    chronoFlash.restart();
    monChronoPixels.restart();
 
    // Reinitialiser les valeurs OSC
    monOsc.sendInt("/etape", 1);
    monOsc.sendInt("/tours", 0);
    monOsc.sendInt("/couleur", 0);
    monOsc.sendInt("/etat", 0);
    monOsc.sendInt("/bip", 0);
    monOsc.sendInt("/code", 0);
    monOsc.sendInt("/chiffre", 0);
}
 
// RECEPTION OSC
void traiterMessageOsc(MicroOscMessage &message)
{
    if (message.checkOscAddressAndTypeTags("/restart", "i"))
    {
        int valeur = message.nextAsInt();
 
        if (valeur == 1)
        {
            recommencerJeu();
        }
    }
}