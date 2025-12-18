#include <LiquidCrystal.h>

// LCD : RS, E, D4, D5, D6, D7
LiquidCrystal lcd(2, 3, 4, 5, 6, 7);

// Broches
const int pinBoutonMode  = 8;   // Change entre NORMAL / CONFIG
const int pinBoutonMesure = 9;  // Démarrer la mesure
const int pinPot         = A0;

// Paramètres de temps
const unsigned long tempsCompteRebours = 3000; // 3 s en ms

// Seuil pour considérer que le pot est à "0"
const int seuilZero = 30;  // Ajuster si nécessaire

// Variables d’état
bool enConfiguration   = false;  // false = NORMAL, true = CONFIG
bool enCompteRebours   = false;  // true pendant le compte à rebours
bool compteEstConfig   = false;  // true si le compte est pour CONFIG, sinon NORMAL
unsigned long debutCompte = 0;

int valeurMAX      = 0;
int derniereMesure = 0;

// États précédents des boutons pour détecter un front
bool etatPrecMode  = HIGH;
bool etatPrecMesure = HIGH;

// -----------------------------------------------------------
// LECTURE FILTRÉE DU POTENTIOMÈTRE (MOYENNE MOBILE)
// -----------------------------------------------------------
int lirePotFiltre() {
  const byte N = 16;
  static int buffer[N];
  static long somme = 0;
  static byte idx = 0;
  static bool plein = false;

  int lecture = analogRead(pinPot);

  somme -= buffer[idx];
  buffer[idx] = lecture;
  somme += lecture;

  idx++;
  if (idx >= N) {
    idx = 0;
    plein = true;
  }

  if (plein) {
    return somme / N;
  } else if (idx > 0) {
    return somme / idx;
  } else {
    return lecture;
  }
}

// Détecter un front HIGH -> LOW (pression)
bool boutonAppuye(int pin, bool &etatPrec) {
  bool etat = digitalRead(pin);
  bool front = (etatPrec == HIGH && etat == LOW);
  etatPrec = etat;
  return front;
}

void setup() {
  pinMode(pinBoutonMode,  INPUT_PULLUP);
  pinMode(pinBoutonMesure, INPUT_PULLUP);
  pinMode(pinPot,         INPUT);

  lcd.begin(16, 2);
  lcd.clear();
  lcd.print("Appareil PEF");
  lcd.setCursor(0, 1);
  lcd.print("Demarrage...");
  delay(2000);
  lcd.clear();
}

void loop() {
  if (boutonAppuye(pinBoutonMode, etatPrecMode)) {
    enConfiguration = !enConfiguration;
    enCompteRebours = false;
    lcd.clear();
    if (enConfiguration) {
      lcd.print("Mode CONFIG");
    } else {
      lcd.print("Mode NORMAL");
    }
    delay(1000);
    lcd.clear();
  }

  int valeurPot = lirePotFiltre();

  if (enCompteRebours) {
    gererCompteRebours(valeurPot);
  } else {
    if (enConfiguration) {
      modeConfigIdle(valeurPot);
    } else {
      modeNormalIdle(valeurPot);
    }
  }
}

// -----------------------------------------------------------
// MODE CONFIGURATION - quand PAS de compte à rebours
// -----------------------------------------------------------
void modeConfigIdle(int valeurPot) {
  lcd.setCursor(0, 0);
  lcd.print("CONFIG MAX     ");

  if (valeurPot <= seuilZero) {
    lcd.setCursor(0, 1);
    lcd.print("Pot=0 Appuye   ");
    if (boutonAppuye(pinBoutonMesure, etatPrecMesure)) {
      debutCompte   = millis();
      enCompteRebours = true;
      compteEstConfig = true;
      lcd.clear();
    }
  } else {
    lcd.setCursor(0, 1);
    lcd.print("Descendre pot  ");
  }
}

// -----------------------------------------------------------
// MODE NORMAL - quand PAS de compte à rebours
// -----------------------------------------------------------
void modeNormalIdle(int valeurPot) {
  lcd.setCursor(0, 0);
  lcd.print("MODE NORMAL    ");

  if (valeurMAX <= 0) {
    lcd.setCursor(0, 1);
    lcd.print("Config MAX     ");
    return;
  }

  if (valeurPot <= seuilZero) {
    lcd.setCursor(0, 1);
    lcd.print("Pot=0 Appuye   ");
    if (boutonAppuye(pinBoutonMesure, etatPrecMesure)) {
      debutCompte    = millis();
      enCompteRebours = true;
      compteEstConfig = false;
      lcd.clear();
    }
  } else {
    lcd.setCursor(0, 1);
    lcd.print("Descendre pot  ");
  }
}

// -----------------------------------------------------------
// GESTION DU COMPTE À REBOURS (CONFIG & NORMAL)
// -----------------------------------------------------------
void gererCompteRebours(int valeurPotActuelle) {
  unsigned long maintenant = millis();
  unsigned long ecoule = maintenant - debutCompte;

  int secondesRestantes = (int)((tempsCompteRebours - ecoule) / 1000) + 1;
  if (secondesRestantes < 0) secondesRestantes = 0;

  lcd.setCursor(0, 0);
  if (compteEstConfig) {
    lcd.print("Config MAX     ");
    lcd.setCursor(0, 1);
    lcd.print("Monter pot     ");
  } else {
    lcd.print("Mesure SOUFFLE ");
    lcd.setCursor(0, 1);
    lcd.print("Bouger pot     ");
  }

  lcd.setCursor(13, 1);
  lcd.print(secondesRestantes);
  lcd.print("s");

  if (ecoule >= tempsCompteRebours) {
    enCompteRebours = false;
    lcd.clear();

    int valeurLue = lirePotFiltre();

    if (compteEstConfig) {
      valeurMAX = valeurLue;
      int maxPourc = map(valeurMAX, 0, 1023, 0, 100);

      lcd.print("MAX=");
      lcd.print(valeurMAX);
      lcd.print(" (");
      lcd.print(maxPourc);
      lcd.print("%)");
      lcd.setCursor(0, 1);
      lcd.print("Mode NORMAL    ");
      enConfiguration = false;
      delay(3000);
      lcd.clear();
    } else {
      derniereMesure = valeurLue;

      float pourcentage = 0;
      if (valeurMAX > 0) {
        pourcentage = (derniereMesure * 100.0) / valeurMAX;
      }

      int dose = 0;
      if (pourcentage <= 50.0)      dose = 2;
      else if (pourcentage <= 80.0) dose = 1;
      else                          dose = 0;

      int potPourc = map(derniereMesure, 0, 1023, 0, 100);

      lcd.print("Mes:");
      lcd.print(derniereMesure);
      lcd.print(" (");
      lcd.print(potPourc);
      lcd.print("%)");

      lcd.setCursor(0, 1);
      lcd.print("Dose: ");
      lcd.print(dose);
      lcd.print("   ");

      delay(4000);
      lcd.clear();
    }
  }
}

