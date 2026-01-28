#include <Arduino.h>
#include <stdint.h>

// Cette macro définie le numéro de pin présente sur la carte Arduino depuis
// laquelle on peut lire en entrée les données du capteur.
#define PIN_SONDE 2

// Cette macro permet de lire le signal présent sur une pin P directement depuis
// le registre correspondant aux pins digitales en mode INPUT. Si du courant
// circule, la valeur retournée sera égale à (1 << P). Si aucun courant n'est
// détecté, la valeur retournée sera égale à 0.
#define LIRE_PIN(P) (PIND & (1 << (P)))

// Cette macro permet de lire sur la pin P tant que la valeur renvoyée est 0.
// La boucle bloque l'exécution du programme tant qu'aucun courant ne circule.
#define ATTENDRE_MONTEE(P) while (!LIRE_PIN(P))

// Cette macro permet de lire sur la pin P tant que la valeur renvoyée est
// différente de 0. La boucle bloque l'exécution du programme tant que du
// courant circule.
#define ATTENDRE_CHUTE(P) while (LIRE_PIN(P))

// Cette fonction :
// - attend que le signal monte,
// - prend une mesure dans le temps en microsecondes (notée 't0'),
// - attend que le signal déscende,
// - attend que le signal monte une seconde fois,
// - prend une seconde mesure dans le temps en microsecondes (notée 't1'),
// - retourne la différence entre les deux mesures (notée 'dt').
// L'idée est que si le delta 'dt' renvoie un nombre relativement petit, on
// considère que le signal est court, et donc que la valeur reçue est 0, et que
// si le nombre est relativement grand, on considère que le signal est long, et
// donc que la valeur reçue est 1.
// Pour faire simple, la valeur renvoyée correspond à la durée d'un signal entre
// deux montées, 'haut' à 'haut'.
inline uint16_t mesure_delta() {
  ATTENDRE_MONTEE(PIN_SONDE);
  uint32_t t0 = micros();
  ATTENDRE_CHUTE(PIN_SONDE);
  ATTENDRE_MONTEE(PIN_SONDE);
  uint32_t t1 = micros();
  uint16_t dt = (t1 - t0);
  return dt;
}

// Cette macro définit le temps maximum en microsecondes que l'on considère
// valide pour la détection d'un entête.
#define ENTETE_MIN_DUREE 750
#define ENTETE_MAX_DUREE 1000

// Cette fonction attend que tous les en-têtes du début de transmission aient
// été trouvés et avance dans le temps pour ignorer le silence entre les
// en-têtes et le début des trames de données.
// La sonde de température commence par envoyer trois signaux :
// - deux signaux relativement courts, dont la durée maximale ne dépasse pas la
//   valeur de la macro 'ENTETE_MAX_DUREE',
// - un signal long représentant le début du silence jusqu'au premier signal du
//   début de la première trame de données. En moyenne, ce signal dure 10
//   millisecondes.
inline void attendre_entete() {
  uint8_t compteur_entete = 0; // Le compteur d'en-têtes trouvés.
  uint16_t dt = 0;             // La valeur stockant la durée d'un signal.

  // Tant que les deux en-têtes n'ont pas été trouvés, on bloque l'exécution du
  // programme et la recherche continue.
  while (compteur_entete < 2) {
    dt = mesure_delta();
    // Si la durée du signal trouvée est inférieure ou égale à la durée maximale
    // définie d'un signal d'en-tête, on considère qu'il s'agit effectivement
    // d'un en-tête. Le compteur est donc incrémenté.
    if (dt >= ENTETE_MIN_DUREE && dt <= ENTETE_MAX_DUREE) {
      ++compteur_entete;
    }
    // Sinon, on repars de zéro, puisqu'il peut s'agir de bruit électrique dans
    // l'environement de la mesure.
    else {
      compteur_entete = 0;
    }
  }

  ATTENDRE_CHUTE(PIN_SONDE);
  ATTENDRE_MONTEE(PIN_SONDE);
}

#define SIGNAL_MIN_DUREE 1450
#define SIGNAL_MOYENNE_DUREE 1975
#define SIGNAL_MAX_DUREE 2500

inline int8_t capturer_bit() {
  uint16_t dt = mesure_delta();

  if (dt >= SIGNAL_MIN_DUREE && dt < SIGNAL_MOYENNE_DUREE) {
    return 0;
  }
  if (dt >= SIGNAL_MOYENNE_DUREE && dt <= SIGNAL_MAX_DUREE) {
    return 1;
  }
  return -1; // erreur d'alignement du signal de la trame.
}

#define BITS_PAR_TRAME 35

inline bool capturer_trame(uint64_t *sortie_trame) {
  *sortie_trame = 0;

  for (int8_t i = 0; i <= BITS_PAR_TRAME; ++i) {
    int8_t bit = capturer_bit();
    if (bit == -1) {
      return false;
    }
    *sortie_trame |= (uint64_t)bit << (BITS_PAR_TRAME - i);
  }
  return true;
}

inline void afficher_32_bits(uint32_t n) {
  for (int8_t indexe_bit = 31; indexe_bit >= 0; --indexe_bit) {
    if ((n & (1 << indexe_bit)) == 0) {
      Serial.print(0);
    } else {
      Serial.print(1);
    }
  }
}

inline void afficher_64_bits(uint64_t n) {
  uint32_t bits_poids_fort = (n >> 32);
  uint32_t bits_poids_faible = (n & 0xFFFFFFFF);

  afficher_32_bits(bits_poids_fort);
  afficher_32_bits(bits_poids_faible);
}

inline void afficher_trame_brute(uint64_t trame) {
  afficher_64_bits(trame);
  Serial.println();
}

inline void afficher_details_trame(uint64_t trame) {
  uint8_t cannal = (trame >> 24) & 0x7;
  uint16_t tempeature = (((trame >> 16) & 0xFF) << 4) | ((trame >> 12) & 0xF);

  Serial.print("Le cannal ");
  Serial.print(cannal + 1);
  Serial.print(" a transmis ");
  Serial.print(tempeature / 10.0);
  Serial.println("°c");
  Serial.println("Valeur brute de la trame :");
  afficher_trame_brute(trame);
}

#define VERIFICATION_TRAME_ATTENDUE 0xF00
#define VERIFIE_TRAME(T) (T & 0xFFF) == VERIFICATION_TRAME_ATTENDUE
#define NOMBRE_TOTAL_TRAMES 12

void setup() {
  Serial.begin(115200);
  DDRD &= ~(1 << PIN_SONDE); // pinMode(PIN_SONDE, INPUT);
}

void loop() {
  uint64_t trame = 0;

  attendre_entete();

  for (uint8_t i = 0; i < NOMBRE_TOTAL_TRAMES; ++i) {
    if (capturer_trame(&trame) && VERIFIE_TRAME(trame)) {
      afficher_details_trame(trame);
      continue;
    }
    if (trame != 0) {
      Serial.print("Erreur d'alignement de trame :");
      afficher_trame_brute(trame);
    }
    return;
  }
}
