#include <stdio.h>
#include <stdint.h>

// struct de la machine m2m avec registres et memoire
typedef struct {
    uint16_t memoire[512]; 
    int16_t ACC;       
    int16_t XR;
    uint16_t IR;
    uint16_t PC;
    int N;
    int Z;
    int STATUS;
} Machinem2m;

// tt les opcodes de la machine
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

// les diff modes d'adressage
typedef enum {
    MODE_IMMEDIATE, 
    MODE_DIRECT, 
    MODE_INDIRECT, 
    MODE_INDEXE, 
    NB_MODES
} Mode;

const char * NOMS_MODES[NB_MODES] = {
    "IMMEDIATE", 
    "DIRECT", 
    "INDIRECT", 
    "INDEXE"
};


const char * SYMBOLES_MODES[NB_MODES] = {
    "",   // 0 :  imediat
    "&",  // 1 : direct -> &
    "*",  // 2 : indirect -> *
    "#"   // 3 : indexe -> #
};



/*Initialisation de la structure machine*/
void initialiser_machine(Machinem2m *m) {
    /*
    Remet  tout les cases memoire et registres à 0 et STATUS à 1

    Arg(s):
    -m[Machinem2m *]: pointeur vers la machine à init

    Return:
    rien
    */
    for (int i = 0; i < 512; i++) {
        m->memoire[i] = 0;
    }
    m->ACC = 0;
    m->XR = 0;
    m->IR = 0;
    m->PC = 0;
    m->N = 0;
    m->Z = 0;
    m->STATUS = 1;
}

/*Affichage dela machine*/
void afficher_machine(Machinem2m *m){
    /*
    Affiche l'etat actuel des registres et drapeaux

    Arg(s):
    -m[Machinem2m *]: pointeur vers la machine à afficher

    Return:
    rien
    */
    printf("PC: %d - IR: 0x%X- ACC: %d - XR: %d - N:%d - Z: %d\n___________________________________\n",m->PC, m->IR, m->ACC, m->XR, m->N, m->Z);
}




/* Fonction de Mode */
int16_t mode_immediat(uint16_t ofield) {
    /*
    Recup une valeur immediate sur 9 bits avec gestion du signe

    Arg(s):
    -ofield[uint16_t]: champ operande sur 9 bits

    Return:
    la valeur signée sur 16 bits
    */
    if (ofield & 0x0100) {
        return (int16_t)(ofield | 0xFE00);
    }
    return (int16_t)ofield;
}

int16_t mode_direct(uint16_t ofield,Machinem2m *m) {
    /*
    Lit directment la valeur en memoire à l'adresse ofield

    Arg(s):
    -ofield[uint16_t]: adresse memoire
    -m[Machinem2m *]: pointeur vers la machine

    Return:
    la valeur lue ou 0 si hors memoire
    */
    if (ofield >= 512) {
        printf("Erreur : adresse mémoire %d \n", ofield);
        return 0;
    }
    return m->memoire[ofield];
}

int16_t mode_indirect(uint16_t ofield,Machinem2m *m) {
    /*
    Lit une valeur en mode indirect (adresse  dans la memoire puis valeur finale)

    Arg(s):
    -ofield[uint16_t]: adresse de la 1ere case memoire
    -m[Machinem2m *]: pointeur vers la machine

    Return:
    la valeur finale ou 0 si erreur
    */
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
    /*
    Lit une valeur en mode indexé avec XR

    Arg(s):
    -ofield[uint16_t]: adresse de base
    -m[Machinem2m *]: pointeur vers la machine

    Return:
    la valeur à l'adresse ofield + XR ou 0 si erreur
    */
    int adresse_finale = ofield + m->XR;
    if (adresse_finale < 0 || adresse_finale >= 512) {
        printf("Erreur : adresse indexée %d \n", adresse_finale);
        return 0;
    }
    return m->memoire[adresse_finale];
}









int16_t lire_valeur (Machinem2m *m, uint8_t mode, uint16_t ofield){
    /*
    Choisit le bon mode et recup la valeur selon l'adressage

    Arg(s):
    -m[Machinem2m *]: pointeur vers la machine
    -mode[uint8_t]: mode d'adressage utilisé
    -ofield[uint16_t]: champ operande

    Return:
    la valeur récupérée ou 0 si mode pas connu
    */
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
    /*
    Calcule et renvoi l'adresse memoire finale pr les ecritures et sauts

    Arg(s):
    -m[Machinem2m *]: pointeur vers la machine
    -mode[uint8_t]: mode d'adressage (direct, indirect, indexe)
    -ofield[uint16_t]: champ operande

    Return:
    l'adresse valide (0 à 511) ou -1 si erreur
    */
    if (mode == MODE_DIRECT) {
        if (ofield >= 512) {
            printf("Erreur : adresse %d\n", ofield);
            return -1;
        }
        return ofield; 
    }
    // mode indirect
    else if (mode == MODE_INDIRECT) {
        if (ofield >= 512) {
            printf("Erreur : première adresse %d\n", ofield);
            return -1;
        }
        int adresse_cible = m->memoire[ofield]; 
        if (adresse_cible < 0 || adresse_cible >= 512) {
            printf("Erreur : deuxième adresse %d\n", adresse_cible);
            return -1;
        }
        return adresse_cible;
    }
    
    // mode indexe
    else if (mode == MODE_INDEXE) {
        int adresse_finale = ofield + m->XR;
        if (adresse_finale < 0 || adresse_finale >= 512) {
            printf("Erreur : adresse indexée %d\n", adresse_finale);
            return -1;
        }
        return adresse_finale; 
    }
    return -1;
}



void executer_une_instruction(Machinem2m *m,Opcode opcode, uint8_t mode, uint16_t operande  ) {
    /*
    Execute l'instruction decodee et met à jour les registres / drapeaux

    Arg(s):
    -m[Machinem2m *]: pointeur vers la machine
    -opcode[Opcode]: code de l'instruction à executer
    -mode[uint8_t]: mode d'adressage
    -operande[uint16_t]: operande de l'instruction

    Return:
    rien
    */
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
            m->XR = valeur;
            m->N = (m->XR < 0);
            m->Z = (m->XR == 0);
            break;
        }
        case OP_ADX: {
            int16_t valeur = lire_valeur(m, mode, operande);
            m->XR = m->XR + valeur;
            m->N = (m->XR < 0);
            m->Z = (m->XR == 0);
            break;
        }
        case OP_SBX: {
            int16_t valeur = lire_valeur(m, mode, operande);
            m->XR = m->XR - valeur;
            m->N = (m->XR < 0);
            m->Z = (m->XR == 0);
            break;
        }
        case OP_CPA: {
            int16_t valeur = lire_valeur(m, mode, operande);
            m->N = (m->ACC < valeur);
            m->Z = (m->ACC == valeur);
            break;
        }
        case OP_CPX: {
            int16_t valeur = lire_valeur(m, mode, operande);
            m->N = (m->XR < valeur);
            m->Z = (m->XR == valeur);
            break;
        }
        /* instruction pour ecrire */
        case OP_STA: {
            int adresse = choper_adresse(m, mode, operande);
            if (adresse != -1) {
                m->memoire[adresse] = m->ACC; 
            }
            break;
        }

        case OP_STX: {
            int adresse = choper_adresse(m, mode, operande);
            if (adresse != -1) {
                m->memoire[adresse] = m->XR; 
            }
            break;
        }

        /* instructioin branch*/
        case OP_BRI: {
            int adresse = choper_adresse(m, mode, operande);
            if (adresse != -1) {
                m->PC = adresse; 
            }
            break;
        }

        case OP_BZT: {
            int adresse = choper_adresse(m, mode, operande);
            if (adresse != -1 && m->Z == 1) {
                m->PC = adresse;
            }
            break;
        }
        case OP_BZF: {
            int adresse = choper_adresse(m, mode, operande);
            if (adresse != -1 && m->Z == 0) {
                m->PC = adresse;
            }
            break;
        }
        case OP_BNT: {
            int adresse = choper_adresse(m, mode, operande);
            if (adresse != -1 && m->N == 1) {
                m->PC = adresse;
            }
            break;
        }
        case OP_BNF: {
            int adresse = choper_adresse(m, mode, operande);
            if (adresse != -1 && m->N == 0) {
                m->PC = adresse;
            }
            break;
        }
        /*instructio speciale*/
        case OP_INP: {
            printf("entrer un nombre :");
            int input;
            scanf("%d", &input);
            m->ACC = (int16_t)input;
            m->N = (m->ACC < 0);
            m->Z = (m->ACC == 0);
            break;
        }
        case OP_OUT: {
            printf("output: %d\n", m->ACC);
            break;
        }
        /*instruction de fin*/
        case OP_STP: {
            int16_t valeur = lire_valeur(m, mode, operande);
            m->ACC = valeur;
            m->STATUS = 0;
            printf("Arrêt du programme : %d.\n", m->ACC);
            break;
        }
        case NB_OPCODES: {
            break;
        }
}
}



void decoder(Machinem2m *m) {
    /*
    Lit le mot à PC, decoupe opcode/mode/operande et lance l'execution

    Arg(s):
    -m[Machinem2m *]: pointeur vers la machine

    Return:
    rien
    */
    m->IR = m->memoire[m->PC];
    m->PC++;

    Opcode opcode = m->IR & 0x1F; 
    uint8_t mode = (m->IR >> 5) & 0x03; 
    uint16_t operande = (m->IR >> 7) & 0x1FF;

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

int chargement_fichier_bin(const char *nom_fichier, Machinem2m * m){
    /*
    Charge un fichier .bin  dans la memoire de la machine

    Arg(s):
    -nom_fichier[const char *]: chemin du fichier binaire
    -m[Machinem2m *]: pointeur vers la machine

    Return:
    1 si ok, 0 si erreur
    */
    FILE * fichier = fopen(nom_fichier, "rb");
    if (fichier == NULL) {
        printf("erreur : le fichier fonctionne pas : %s\n", nom_fichier);
        return 0; 
    }

    fread(m->memoire, sizeof(uint16_t), 512, fichier);
    fclose(fichier);
    return 1;
} 

int main(int argc, char *argv[]) {

    if (argc < 2) {
        printf("Pas de fichier fourni");
        return 1;
    }

    Machinem2m ma_machine;      
    initialiser_machine(&ma_machine);

    chargement_fichier_bin(argv[1], &ma_machine);

    afficher_machine(&ma_machine);

    while (ma_machine.STATUS == 1)
    {
        decoder(&ma_machine);
        afficher_machine(&ma_machine);
    }

    return 0;
}

/*
gcc -Wall -Wextra test2.c -o test1
./test1
*/