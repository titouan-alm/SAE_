#include <stdio.h>
#include <stdint.h>

typedef struct {
    uint16_t memoire[512]; 
    int16_t ACC;       
    int16_t XR;
    uint16_t IR;
    uint16_t PC;
    int N;
    int Z;
} Machinem2m;

typedef enum {
    OP_LDA, 
    OP_STA,
    OP_ADA, 
    OP_SBA,
    OP_LDX, 
    OP_STX, 
    OP_ADX, 
    OP_SBX,
    OP_CPA, 
    OP_CPX, 
    OP_BRI, 
    OP_BZT,
    OP_BZF, 
    OP_BNT, 
    OP_BNF, 
    OP_INP,
    OP_OUT, 
    OP_STP,
    NB_OPCODES
} Opcode;

const char * NOMS_OPCODES[NB_OPCODES] = {
    "LDA", 
    "STA", 
    "ADA", 
    "SBA",
    "LDX", 
    "STX", 
    "ADX", 
    "SBX",
    "CPA", 
    "CPX", 
    "BRI", 
    "BZT",
    "BZF", 
    "BNT", 
    "BNF", 
    "INP",
    "OUT", 
    "STP"
};

typedef enum {
    MODE_IMMEDIATE, MODE_DIRECT, MODE_INDIRECT, MODE_INDEXE, NB_MODES
} Mode;

const char * NOMS_MODES[NB_MODES] = {
    "IMMEDIATE", "DIRECT", "INDIRECT", "INDEXE"
};


const char * SYMBOLES_MODES[NB_MODES] = {
    "",   // 0 :  imediat
    "&",  // 1 : direct -> &
    "*",  // 2 : indirect -> *
    "#"   // 3 : indexe -> #
};



/*Initialisation de la structure machine*/
void initialiser_machine(Machinem2m *m) {
    for (int i = 0; i < 512; i++) {
        m->memoire[i] = 0;
    }
    m->ACC = 0;
    m->XR = 0;
    m->IR = 0;
    m->PC = 0;
    m->N = 0;
    m->Z = 0;
}

/*Affichage dela machine*/
void afficher_machine(Machinem2m *m){
    printf("PC: %d - IR: 0x%X- ACC: %d - XR: %d - N:%d - Z: %d\n",m->PC, m->IR, m->ACC, m->XR, m->N, m->Z);
}




/* Fonction de Mode */
int16_t mode_immediat(uint16_t ofield) {
    /* Juste vérifie si c'est un chiffre négatif */
    if (ofield & 0x0100) {
        return (int16_t)(ofield | 0xFE00);
    }
    return (int16_t)ofield;
}

int16_t mode_direct(uint16_t ofield,Machinem2m *m) {
    if (ofield >= 512) {
        printf("Erreur : adresse mémoire %d \n", ofield);
        return 0;
    }
    return m->memoire[ofield];
}

int16_t mode_indirect(uint16_t ofield,Machinem2m *m) {

    if (ofield >= 512) {
        printf("Erreur : première adresse %d \n", ofield);
        return 0;
    }

    int16_t adresse_cible = m->memoire[ofield];

    if (adresse_cible < 0 || adresse_cible >= 512) {
        printf("Erreur : deuxième adresse %d\n", adresse_cible);
        return 0;
    }
    return m->memoire[adresse_cible];
}

int16_t mode_indexe(uint16_t ofield,Machinem2m *m) {

    int adresse_finale = ofield + m->XR;
    if (adresse_finale < 0 || adresse_finale >= 512) {
        printf("Erreur : adresse indexée %d \n", adresse_finale);
        return 0;
    }
    return m->memoire[adresse_finale];
}









int16_t lire_valeur (Machinem2m *m, uint8_t mode, uint16_t ofield){
    if (mode == MODE_IMMEDIATE) {
        return mode_immediat(ofield);
    } 
    else if (mode == MODE_DIRECT) {
        return mode_direct(ofield, m);
    } 
    else if (mode == MODE_INDIRECT) {
        return mode_indirect(ofield, m);
    } 
    else if (mode == MODE_INDEXE) {
        return mode_indexe(ofield, m);
    }

    printf("Erreur : mode pas conni %d\n", mode);
    return 0;
}





int choper_adresse (Machinem2m *m, uint8_t mode, uint16_t ofield){
    if (mode == MODE_DIRECT) {
        if (ofield >= 512) {
            printf("Erreur : adresse %d\n", ofield);
            return 0;
        }
        return ofield; 
    }
    // mode indirect
    else if (mode == MODE_INDIRECT) {
        if (ofield >= 512) {
            printf("Erreur : première adresse %d\n", ofield);
            return 0;
        }
        int adresse_cible = m->memoire[ofield]; 
        if (adresse_cible < 0 || adresse_cible >= 512) {
            printf("Erreur : deuxième adresse %d\n", adresse_cible);
            return 0;
        }
        return adresse_cible;
    }
    
    // mode indexe
    else if (mode == MODE_INDEXE) {
        int adresse_finale = ofield + m->XR;
        if (adresse_finale < 0 || adresse_finale >= 512) {
            printf("Erreur : adresse indexée %d\n", adresse_finale);
            return 0;
        }
        return adresse_finale; 
    }
    return 0;
}

void executer_une_instruction(Machinem2m *m,Opcode opcode, uint8_t mode, u_int16_t operande  ) {
    m->IR = m->memoire[m->PC];
    m->PC++;

    switch (opcode) {

        /* Instruction pour lire valeur*/
        case OP_LDA: {
            int16_t valeur = lire_valeur(m, mode, operande); 
            m->ACC = valeur;
            m->N = (m->ACC < 0);
            m->Z = (m->ACC == 0);
            break;
        }

        case OP_ADA: {
            int16_t valeur = lire_valeur(m, mode, operande);
            m->ACC = m->ACC + valeur;
            m->N = (m->ACC < 0);
            m->Z = (m->ACC == 0);
            break;
        }

        case OP_SBA: {
            int16_t valeur = lire_valeur(m, mode, operande);
            m->ACC = m->ACC - valeur;
            m->N = (m->ACC < 0);
            m->Z = (m->ACC == 0);
            break;
        }
        case OP_LDX: {
            int16_t valeur = lire_valeur(m, mode, operande); 
            m->ACC = valeur;
            m->N = (m->ACC < 0);
            m->Z = (m->ACC == 0);
            break;
        }
        case OP_ADX: {
            
        }
        case OP_SBX: {
            
        }
        case OP_CPA: {
            
        }
        case OP_CPX: {
            
        }
        /* instruction pour ecrire */
        case OP_STA: {

        }

        case OP_STX: {

        }

        /* instructioin branch*/
        case OP_BRI: {

        }

        case OP_BZT: {

        }
        case OP_BZF: {
            
        }
        case OP_BNT: {
            
        }
        case OP_BNF: {
            
        }
}
}


void decoder(Machinem2m *m) {

    Opcode opcode = m->memoire[0] & 0x1F; 
    uint8_t mode = (m->memoire[0] >> 5) & 0x03; 
    uint16_t operande = (m->memoire[0] >> 7) & 0x1FF;

    if (opcode < NB_OPCODES) {
        printf("Opcode : %s - numro %d\n", NOMS_OPCODES[opcode], opcode);
    } else {
        printf("Erreur sur l'opcode numero %d\n", opcode);
        return; 
    }

    if (mode < NB_MODES) {
        printf("Mode : %s - numero %d\n", NOMS_MODES[mode], mode);
    } else {
        printf("Erreur sur le mode numero %d\n", mode);
        return;
    }

    
    printf("Résultat : %s %s%d\n", NOMS_OPCODES[opcode], SYMBOLES_MODES[mode], operande);
    executer_une_instruction(m, opcode, mode, operande);
}


int main() {
    Machinem2m ma_machine;      
    initialiser_machine(&ma_machine);
    afficher_machine(&ma_machine);

    ma_machine.memoire[0] = 0x04A2; 
    decoder(&ma_machine);

    return 0;
}

/*
gcc -Wall -Wextra test2.c -o test1
./test1
*/