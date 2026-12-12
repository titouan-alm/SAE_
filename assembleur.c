#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define TAILLE_LIGNE 512


// struct  pourstocker une ligne decoupée du fichier asm
typedef struct {
    int numero_ligne;
    char label[10];
    char instruction[10];
    char operande[32];
} LigneAsm;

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

// les modes d'adressage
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


// table  pourgarder les labels et leur adresse
typedef struct {
    char nom[10];
    int adresse;
} TableLabel;

// un noeud de l'ast (passe 1)
typedef struct {
    int numero_ligne;
    int adresse_memoire;
    int opcode;
    int mode;
    int est_un_label;
    int operande;
    char nom_label[32];
    uint16_t resultat;
} NoeudAST;


/*test que c'est bien lettre et chiffre*/
int est_alphanumerique(char mot[]) {
    /*
    Verifie si un mot contient que des lettres et chiffres

    Arg(s):
    -mot[char[]]: le mot a verifier

    Return:
    1 si ok, 0 sinon
    */
    for (int i = 0; mot[i] != '\0'; i++) {
        if (!isalnum(mot[i])) {
            return 0;
        }
    }
    return 1;
}

int chercher_label(TableLabel table[], int nb_label, char nom_cherche[]) {
    /*
    Cherche un label  dans la table des labels

    Arg(s):
    -table[TableLabel[]]: tableau des labels enregistrés
    -nb_label[int]: nb de labels ds la table
    -nom_cherche[char[]]: nom du label qu'on cherche

    Return:
    l'adresse du label ou -1 si pas trouvé
    */
    for (int i = 0; i < nb_label; i++) {
        if (strcmp(table[i].nom, nom_cherche) == 0) {
            return table[i].adresse;
        }
    }
    return -1;
}

void convertisseur(NoeudAST *noeud){
    /*
    Fabrique le mot binaire de 16 bits a partir d'un noeud de l'ast

    Arg(s):
    -noeud[NoeudAST *]: pointeur vers le noeud a convertir

    Return:
    rien
    */

    noeud->resultat = ((noeud->operande & 0x1FF) << 7) | ((noeud->mode & 0x03) << 5) | (noeud->opcode & 0x1F);

}

int comparateur(char instruction[], char operande[], int numero_ligne, NoeudAST *noeud) {
    /*
    Verif l'instruction et le mode et remplit qlq champs du noeud ast

    Arg(s):
    -instruction[char[]]: mnemonique de la ligne
    -operande[char[]]: operande brut (avec ou sans symbole / label)
    -numero_ligne[int]: numero de ligne  dans le fichier
    -noeud[NoeudAST *]: structure a remplir

    Return:
    1 si valide, -1 si erreur
    */
    noeud->numero_ligne = numero_ligne;
    noeud->est_un_label = 0;
    noeud->nom_label[0] = '\0';
    
    Mode mode;

    if (operande[0] == '&') {
        mode = MODE_DIRECT;
        noeud->mode = mode;
        if (isdigit(operande[1]) || operande[1] == '-') {
            noeud->est_un_label = 0;
            noeud->operande = atoi(&operande[1]);
        } else {
            noeud->est_un_label = 1;
            snprintf(noeud->nom_label, sizeof(noeud->nom_label), "%s", &operande[1]);
        }
    } else if (operande[0] == '*') {
        mode = MODE_INDIRECT;
        noeud->mode = mode;
        if (isdigit(operande[1]) || operande[1] == '-') {
            noeud->est_un_label = 0;
            noeud->operande = atoi(&operande[1]);
        } else {
            noeud->est_un_label = 1;
            snprintf(noeud->nom_label, sizeof(noeud->nom_label), "%s", &operande[1]);
        }

    } else if (operande[0] == '#') {
        mode = MODE_INDEXE;
        noeud->mode = mode;
        if (isdigit(operande[1]) || operande[1] == '-') {
            noeud->est_un_label = 0;
            noeud->operande = atoi(&operande[1]);
        } else {
            noeud->est_un_label = 1;
            snprintf(noeud->nom_label, sizeof(noeud->nom_label), "%s", &operande[1]);
        }
    } else {
        mode = MODE_IMMEDIATE;
        noeud->mode = mode;
        if (isdigit(operande[0]) || operande[0] == '-') {
            noeud->est_un_label = 0;
            noeud->operande = atoi(&operande[0]);
        } else {
            noeud->est_un_label = 1;
            snprintf(noeud->nom_label, sizeof(noeud->nom_label), "%s", operande);
        }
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
        noeud->opcode=opcode_trouve;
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


int analyser_ligne(char ligne[], LigneAsm *res, NoeudAST ast[], int *nb_noeuds, TableLabel table_label[], int *nb_label, int *adresse_actuel) {
    /*
    Découpe une ligne asm, enregistre les labels et ajoute le noeud dans l'ast

    Arg(s):
    -ligne[char[]]: ligne brute lue ds le fichier
    -res[LigneAsm *]: struct  pourstocker les morceaux de la ligne
    -ast[NoeudAST[]]: tableau de l'ast
    -nb_noeuds[int *]: pointeur vers le nb de noeuds
    -table_label[TableLabel[]]: table des labels
    -nb_label[int *]: pointeur vers le nb de labels
    -adresse_actuel[int *]: pointeur vers l'adresse memoire courante

    Return:
    1 si ligne ok, 0 si commentaire/vide, -1 si erreur
    */

    NoeudAST nouveau_noeud;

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
        if (chercher_label(table_label, *nb_label, res->label) != -1) {
            printf("ligne %d: erreur label %s deja present\n", res->numero_ligne, res->label);
            return -1;
        }
        snprintf(table_label[*nb_label].nom, sizeof(table_label[*nb_label].nom), "%s", res->label);
        table_label[*nb_label].adresse = *adresse_actuel;
        (*nb_label)++;
    }
    /*skip espace*/
    while (ligne[i] == ' ' || ligne[i] == '\t') {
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
    while (ligne[i] == ' ' || ligne[i] == '\t') {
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

    
    if (comparateur(res->instruction, res->operande, res->numero_ligne, &nouveau_noeud) == -1) {
        return -1;
    }
    nouveau_noeud.adresse_memoire = *adresse_actuel;

    ast[*nb_noeuds] = nouveau_noeud;
    (*nb_noeuds)++;
    (*adresse_actuel)++;

    return 1;
}


int generer_le_binaire(NoeudAST ast[], int nb_noeuds, TableLabel table_label[], int nb_label, uint16_t memoire[]) {
    /*
    Genere  tout le binaire a partir de l'ast et remplit la memoire (etape 7)

    Arg(s):
    -ast[NoeudAST[]]: tableau de l'ast
    -nb_noeuds[int]: nb de noeuds  dans l'ast
    -table_label[TableLabel[]]: table des labels
    -nb_label[int]: nb de labels
    -memoire[uint16_t[]]: tableau memoire de sortie

    Return:
    1 si ok, -1 si label inconnu
    */
    for (int i = 0; i < nb_noeuds; i++) {

        if (ast[i].est_un_label == 1) {
            int adresse_trouvee = chercher_label(table_label, nb_label, ast[i].nom_label);
            if (adresse_trouvee == -1) {
                printf("ligne %d : erreur label %s\n", ast[i].numero_ligne, ast[i].nom_label);
                return -1;
            }
            ast[i].operande = adresse_trouvee;
        }



        convertisseur(&ast[i]);
        memoire[ast[i].adresse_memoire] = ast[i].resultat;

    }
    return 1;
}


void afficher_ligne(LigneAsm *l) {
    /*
    Affiche juste une ligne asm découpée  pourdebug

    Arg(s):
    -l[LigneAsm *]: pointeur vers la ligne a afficher

    Return:
    rien
    */

    printf("Ligne : %d, label: [%s] - instruction: [%s] - operande : [%s]\n",l->numero_ligne, l->label, l->instruction, l->operande);
    printf("\n____________________________________________________________________________________________\n");
}


int main(int argc, char *argv[]) {

    char buffer[TAILLE_LIGNE];
    int num_ligne = 0;
    int nb_good = 0;
    int nb_erreurs = 0;
    char nom_fichier[512];
    uint16_t memoire[512] = {0};
    int adresse_actuel = 0;

    TableLabel table_label[512];
    int nb_label = 0;

    NoeudAST ast[512];
    int nb_noeuds = 0;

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

        int resultat = analyser_ligne(buffer, &ma_ligne, ast, &nb_noeuds, table_label, &nb_label, &adresse_actuel);
        if (resultat == 1) {
            nb_good++;
        } else if (resultat == -1) {
            nb_erreurs++;
        }
    }
    fclose(fichier);

    printf("\ntble des label\n");

    for (int i = 0; i < nb_label; i++) {
        printf("label : %s -> adresse :%d\n", table_label[i].nom, table_label[i].adresse);
    }

    printf("\nast: nb instr: %d \n", nb_noeuds);
    for (int i = 0; i < nb_noeuds; i++) {
        printf("Adresse %d - ligne %d : opcode= %d, mode = %d", ast[i].adresse_memoire, ast[i].numero_ligne, ast[i].opcode, ast[i].mode);
        if (ast[i].est_un_label) {
            printf("label=%s\n", ast[i].nom_label);
        } else {
            printf("val=%d\n", ast[i].operande);
        }
    }

    generer_le_binaire(ast, nb_noeuds, table_label, nb_label, memoire);

    printf("\n\n\n____________________________________________________________________________________________\n");
    printf("\n bilan: %d lignes lues, %d instructions valides, %d erreurs.\n",num_ligne, nb_good, nb_erreurs);
    printf("\n____________________________________________________________________________________________\n");

    printf("\n tableau memoire:\n");
    for (int i = 0; i < adresse_actuel; i++) {
        printf("memoire[%d]=0x%04X\n", i, memoire[i]);
    }


    FILE *fichier_bin = fopen("sortie.bin", "wb");
    if (fichier_bin == NULL) {
        printf("impossible de creer le file\n");
        return 1;
    }
    fwrite(memoire, sizeof(uint16_t), adresse_actuel, fichier_bin);
    fclose(fichier_bin);
    printf("\n!!!!!!!fichier cree avec succes (%d mots) !!!!!!!!!\n", adresse_actuel);

    return 0;
}