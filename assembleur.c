#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define TAILLE_LIGNE 512


typedef struct {
    int numero_ligne;
    char label[10];
    char instruction[10];
    char operande[32];
} LigneAsm;

typedef struct {
    int numero_ligne;
    int opcode;
    int mode;
    int operande;
    uint16_t resultat; 
} LigneBin;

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
    "",   /* 0 :  imediat */
    "&",  /* 1 : direct -> & */
    "*",  /* 2 : indirect -> * */
    "#"   /* 3 : indexe -> # */
};


/* Big tableau pour savoir quel mnemonique à quels mode de dispo */
const int MODES_AUTORISES[NB_OPCODES][NB_MODES] = {
    {1, 1, 1, 1}, /* LDA : tout */
    {0, 1, 1, 1}, /* STA : pas immédiat */
    {1, 1, 1, 1}, /* ADA : tout */
    {1, 1, 1, 1}, /* SBA : tout */
    {1, 1, 1, 1}, /* LDX : tout */
    {0, 1, 1, 1}, /* STX : pas immédiat */
    {1, 1, 1, 1}, /* ADX : tout */
    {1, 1, 1, 1}, /* SBX : tout */
    {1, 1, 1, 1}, /* CPA : tout */
    {1, 1, 1, 1}, /* CPX : tout */
    {0, 1, 1, 1}, /* BRI : pas immédiat */
    {0, 1, 1, 1}, /* BZT : pas immédiat */
    {0, 1, 1, 1}, /* BZF : pas immédiat */
    {0, 1, 1, 1}, /* BNT : pas immédiat */
    {0, 1, 1, 1}, /* BNF : pas immédiat */
    {1, 0, 0, 0}, /* INP : pas direct, pas indirect, pas indexe */
    {1, 0, 0, 0}, /* OUT : pas direct, pas indirect, pas indexe  */
    {1, 1, 1, 1}  /* STP : tout */
};

/*test que c'est bien lettre et chiffre*/
int est_alphanumerique(char mot[]) {
    for (int i = 0; mot[i] != '\0'; i++) {
        if (!isalnum(mot[i])) {
            return 0;
        }
    }
    return 1;
}



void convertisseur(LigneBin *lignebin){

    lignebin->resultat = ((lignebin->operande & 0x1FF) << 7) | ((lignebin->mode & 0x03) << 5) | (lignebin->opcode & 0x1F);

}

int comparateur(char instruction[], char operande[], int numero_ligne, LigneBin *lignebin) {
    lignebin->numero_ligne=numero_ligne;
    
    Mode mode;

    if (operande[0] == '&') {
        mode = MODE_DIRECT;
        lignebin->mode = mode;
        lignebin->operande = atoi(&operande[1]);
    } else if (operande[0] == '*') {
        mode = MODE_INDIRECT;
        lignebin->mode = mode;
        lignebin->operande = atoi(&operande[1]);
    } else if (operande[0] == '#') {
        mode = MODE_INDEXE;
        lignebin->mode = mode;
        lignebin->operande = atoi(&operande[1]);
    } else {
        mode = MODE_IMMEDIATE;
        lignebin->mode = mode;
        lignebin->operande = atoi(operande);
    }


    int opcode_trouve = -1;
    for (int i = 0; i < NB_OPCODES; i++) {
        if (strcmp(instruction, NOMS_OPCODES[i]) == 0) {
            opcode_trouve = i;
            break;
        }
    }

    if (opcode_trouve == -1) {
        printf("ligne %d: erreur instruction inconnu(%s)\n", numero_ligne, instruction);
        return -1;
    } else {
        lignebin->opcode=opcode_trouve;
        printf("ligne %d: Opcode autorisé : %s \n",numero_ligne,NOMS_OPCODES[opcode_trouve]);
    }


    if (MODES_AUTORISES[opcode_trouve][mode] == 0) {
        printf("ligne %d : erreur mode %s interdit pour %s\n", numero_ligne, NOMS_MODES[mode], instruction);
        return -1;
    } else {
        printf("ligne %d: Mode autorisé : %s \n",numero_ligne,NOMS_MODES[mode]);
    }

    return 1;

}


int analyser_ligne(char ligne[], LigneAsm *res, uint16_t memoire[], int *adresse_actuel) {
    LigneBin lignebin;
    int i = 0;
    int j = 0;

    res->label[0] = '\0';
    res->instruction[0] = '\0';
    res->operande[0] = '\0';

    /*cas où c'est un commentaire*/
    if (ligne[0] == '*') {
        return 0;
    }


    
    if (ligne[0] != ' ' && ligne[0] != '\n' && ligne[0] != '\0' && ligne[0] != '\t') {
        j = 0;
        while (ligne[i] != ' ' && ligne[i] != '\n' && ligne[i] != '\0'  && ligne[i] != '\t') {
            if (j < 4) {
                res->label[j] = ligne[i];
            }
            j++;
            i++;

        }
        res->label[j] = '\0';


        if (j > 4) {
            printf("ligne %d: erreur le label est trop long\n", res->numero_ligne);
            return -1;
        }
        if (!est_alphanumerique(res->label)) {
            printf(" ligne %d : erreur le label est invalide\n", res->numero_ligne);
            return -1;
        }
    }
    /*skip espace*/
    while (ligne[i] == ' ') {
        i++;
    }

    /*ligne vide*/
    if (ligne[i] == '\n' || ligne[i] == '\0' ) {
        return 0;
    }


    /*instruction*/
    j = 0;
    while (ligne[i] != ' ' && ligne[i] != '\n' && ligne[i] != '\0' && ligne[i] != '\t') {
        if (j < 9) {
            res->instruction[j] = ligne[i];
            j++;


        }

        i++;
    }
    res->instruction[j] = '\0';

    if (j != 3) {
        printf("lige %d: erreur sur la taille de l instruction (%s)\n", res->numero_ligne, res->instruction);
        return -1;
    }


    /*skip espace*/
    while (ligne[i] == ' ' ) {
        i++;
    }

    /*operande*/
    j = 0;
    while (ligne[i] != ' ' && ligne[i] != '\n' && ligne[i] != '\0' && ligne[i] != '\t') {
        if (j < 31) {


            res->operande[j] = ligne[i];
            j++;

        }

        i++;
    }
    res->operande[j] = '\0';

    if (j == 0) {
        printf("ligne %d: erreur   il manque l operande\n", res->numero_ligne);
        return -1;
    }

    int resultat = comparateur(res->instruction, res->operande, res->numero_ligne, &lignebin);

    if (resultat == -1){
        return -1;
    }
    
    convertisseur(&lignebin);
    memoire[*adresse_actuel] = lignebin.resultat;
    *adresse_actuel += 1;


    printf("ligne %d: opcode bin :%d - mode bin : %d - operande bin : %d\n", lignebin.numero_ligne,lignebin.opcode,lignebin.mode,lignebin.operande );
    printf("======================================================================\n");
    printf("============================Résultat==================================\n");
    printf("======================================================================\n");
    printf("ligne %d: %x\n", lignebin.numero_ligne, lignebin.resultat );
    printf("======================================================================\n");

    return 1;
}






void afficher_ligne(LigneAsm *l) {

    printf("Ligne : %d, label: [%s] - instruction: [%s] - operande : [%s]\n",l->numero_ligne, l->label, l->instruction, l->operande);
    printf("\n____________________________________________________________________________________________\n");
}


int main(int argc, char *argv[]) {

    char buffer[TAILLE_LIGNE];
    int num_ligne = 0;
    int nb_ok = 0;
    int nb_erreurs = 0;
    char nom_fichier[512];
    uint16_t memoire[512] = {0};
    int adresse_actuel = 0;

    if (argc >= 2) {
        snprintf(nom_fichier, sizeof(nom_fichier), "%s", argv[1]);
    } else {
        printf("nom du fichier .m2m :");
        scanf("%s", nom_fichier);
    }


    FILE *fichier = fopen(nom_fichier, "r");
    if (fichier == NULL) {
        printf("erreur :impossible d ouvrir le fichier %s\n", nom_fichier);
        return 1;
    }


    while (fgets(buffer, TAILLE_LIGNE, fichier) != NULL) {
        num_ligne++;

        LigneAsm ma_ligne;
        ma_ligne.numero_ligne = num_ligne;


        int resultat = analyser_ligne(buffer, &ma_ligne, memoire, &adresse_actuel);

        if (resultat == 1) {
            afficher_ligne(&ma_ligne);
            nb_ok++;
        } else if (resultat == -1) {
            nb_erreurs++;
        }
    }


    fclose(fichier);

    printf("\n\n\n____________________________________________________________________________________________\n");
    printf("\n bilan: %d lignes lues, %d instructions valides, %d erreurs.\n",num_ligne, nb_ok, nb_erreurs);
    printf("\n____________________________________________________________________________________________\n");

    printf("\n tableau memoire:\n");
    for (int i = 0; i < adresse_actuel; i++) {
        printf("memoire[%d]=0x%04X\n", i, memoire[i]);
    }

    return 0;
}