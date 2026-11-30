#include <stdio.h>
#include <stdint.h>


int16_t memoire[512];
int16_t XR = 0;

typedef enum {
    OP_LDA, OP_STA, OP_ADA, OP_SBA,
    OP_LDX, OP_STX, OP_ADX, OP_SBX,
    OP_CPA, OP_CPX, OP_BRI, OP_BZT,
    OP_BZF, OP_BNT, OP_BNF, OP_INP,
    OP_OUT, OP_STP,
    NB_OPCODES
} Opcode;

const char * NOMS_OPCODES[NB_OPCODES] = {
    "LDA", "STA", "ADA", "SBA",
    "LDX", "STX", "ADX", "SBX",
    "CPA", "CPX", "BRI", "BZT",
    "BZF", "BNT", "BNF", "INP",
    "OUT", "STP"
};

typedef enum {
    MODE_IMMEDIATE, MODE_DIRECT, MODE_INDIRECT, MODE_INDEXE, NB_MODES
} Mode;

const char * NOMS_MODES[NB_MODES] = {
    "IMMEDIATE", "DIRECT", "INDIRECT", "INDEXE"
};


const char * SYMBOLES_MODES[NB_MODES] = {
    "",   // 0 : MODE_IMMEDIATE
    "&",  // 1 : MODE_DIRECT -> &
    "*",  // 2 : MODE_INDIRECT -> *
    "#"   // 3 : MODE_INDEXE -> #
};


/* Fonction de Mode */
int16_t mode_immediat(uint16_t ofield) {
    /* Juste vérifie si c'est un chiffre négatif */
    if (ofield & 0x0100) {
        return (int16_t)(ofield | 0xFE00);
    }
    return (int16_t)ofield;
}

int16_t mode_direct(uint16_t ofield) {
    if (ofield >= 512) {
        printf("Erreur : adresse mémoire %d \n", ofield);
        return 0;
    }
    return memoire[ofield];
}

int16_t mode_indirect(uint16_t ofield) {

    if (ofield >= 512) {
        printf("Erreur : première adresse %d \n", ofield);
        return 0;
    }

    int16_t adresse_cible = memoire[ofield];

    if (adresse_cible < 0 || adresse_cible >= 512) {
        printf("Erreur : deuxième adresse %d\n", adresse_cible);
        return 0;
    }
    return memoire[adresse_cible];
}

int16_t mode_indexe(uint16_t ofield) {

    int adresse_finale = ofield + XR;
    if (adresse_finale < 0 || adresse_finale >= 512) {
        printf("Erreur : adresse indexée %d \n", adresse_finale);
        return 0;
    }
    return memoire[adresse_finale];
}

void decoder(uint16_t instruction) {
    int16_t valeur = 0;

    Opcode opcode = instruction & 0x1F; 
    uint8_t mode = (instruction >> 5) & 0x03; 
    uint16_t operande = (instruction >> 7) & 0x1FF;

    if (opcode < NB_OPCODES) {
        printf("Opcode : %s (numéro %d)\n", NOMS_OPCODES[opcode], opcode);
    } else {
        printf("Erreur sur l'opcode (numéro %d)\n", opcode);
        return; 
    }

    if (mode < NB_MODES) {
        printf("Mode : %s (numéro %d)\n", NOMS_MODES[mode], mode);
    } else {
        printf("Erreur sur le mode (numéro %d)\n", mode);
        return;
    }

    // Choix de la fonction selon le mode
    if (mode == MODE_IMMEDIATE) {
        valeur = mode_immediat(operande);
        printf("Valeur immédiate : %d\n", valeur);
    } 
    else if (mode == MODE_DIRECT) {
        valeur = mode_direct(operande);
        printf("Valeur lue à l'adresse %d : %d\n", operande, valeur);
    } 
    else if (mode == MODE_INDIRECT) {
        valeur = mode_indirect(operande);
        printf("Valeur lue indirectement via l'adresse %d : %d\n", operande, valeur);
    }
    else if (mode == MODE_INDEXE) {
        valeur = mode_indexe(operande);
        printf("Valeur lue à l'adresse (%d + XR) : %d\n", operande, valeur);
    }

    printf("Résultat : %s %s%d\n", NOMS_OPCODES[opcode], SYMBOLES_MODES[mode], valeur);
}

int main() {

    memoire[9] = 25;
    memoire[25] = 12;

    uint16_t test = 0x04A2; 
    decoder(test);

    return 0;
}