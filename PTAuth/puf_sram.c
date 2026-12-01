#include "hal.h"
#include "simpleserial.h"
#include <stdint.h>
////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////

// ---------------------------------------------------------------
// PARAMETRES DE LA LECTURE PAR BLOCS
// ---------------------------------------------------------------
// TAILLE_BLOC doit etre IDENTIQUE a TAILLE_BLOC dans le programme
// Python. Elle doit diviser TAILLE_ZONE (512 / 32 = 16 blocs).
// Le protocole simpleserial accepte jusqu'a ~190 octets par reponse,
// donc 32 octets ne pose aucun probleme.
#define TAILLE_ZONE     512                          // nombre d'octets de SRAM analyses
#define TAILLE_BLOC     32                           // nombre d'octets envoyes par reponse
#define NB_BLOCS        (TAILLE_ZONE / TAILLE_BLOC)  // = 16 blocs
// Section ".noinit" : le demarrage du programme ne met PAS ces octets a zero.
// On retrouve donc dans "zone" la valeur de SRAM obtenue juste apres
// la mise sous tension (c'est ce qu'on veut mesurer : l'empreinte PUF).
#define PUF_SIZE 512u
#define PUF_ZONE (*(volatile uint8_t (*)[PUF_SIZE])0x20002000u)


// ---------------------------------------------------------------
// Commande 'r' : le PC envoie 1 octet = NUMERO DE BLOC (et non plus
// un numero d'octet). On renvoie les TAILLE_BLOC octets du bloc.
//   bloc 0 -> octets   0 a  31
//   bloc 1 -> octets  32 a  63
//   ...
//   bloc 15 -> octets 480 a 511
// ---------------------------------------------------------------
uint8_t authentificate(uint8_t *data , uint8_t dlen)
{
    uint16_t response = 0;

    for (uint8_t i = 0; i < dlen && i < 16; i++) {
        uint8_t byte = data[i] >> 4;
        uint8_t bit  = data[i] & 0x0F;
        uint16_t value = (PUF_ZONE[byte] >> bit) & 1u;
        response |= value << (15 - i);
    }

    uint8_t out[2] = { response >> 8, response & 0xFF };

    // Envoie TAILLE_BLOC octets au PC, en partant du debut du bloc.
    // 'w' = commande de reponse, que Python lit avec simpleserial_read('w', ...)
    simpleserial_put('w', 2, out);

    return 0x00;    // 0x00 = tout s'est bien passe
}

////////////////////////////////////////////////////////////////////
int main(void)
{
    platform_init();
    init_uart();
    trigger_setup();
    simpleserial_init();

    // Declare la commande 'r' : elle attend 1 octet de donnees (le numero de bloc)
    simpleserial_addcmd('a', 16 ,authentificate);

    // Boucle infinie : on attend les commandes envoyees par le PC
    while (1) {
        simpleserial_get();
    }
}
