#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define TAILLE_LIGNE 512


typedef struct {
    int numero_ligne;
    char label[10];
    char instruction[10];
    char operande[32];
} LigneAsm;

/*test que c'est bien lettre et chiffre*/
int est_alphanumerique(char mot[]) {
    for (int i = 0; mot[i] != '\0'; i++) {
        if (!isalnum(mot[i])) {
            return 0;
        }
    }
    return 1;
}



int analyser_ligne(char ligne[], LigneAsm *res) {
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
                printf("blablabla :   %d \n",res->label[j]);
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


    return 1;
}

void afficher_ligne(LigneAsm *l) {

    printf("Ligne : %d, label: [%s] - instruction: [%s] - operande : [%s]\n",l->numero_ligne, l->label, l->instruction, l->operande);
}


int main(int argc, char *argv[]) {

    char buffer[TAILLE_LIGNE];
    int num_ligne = 0;
    int nb_ok = 0;
    int nb_erreurs = 0;
    char nom_fichier[512];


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


        int resultat = analyser_ligne(buffer, &ma_ligne);

        if (resultat == 1) {
            afficher_ligne(&ma_ligne);
            nb_ok++;
        } else if (resultat == -1) {
            nb_erreurs++;
        }
    }


    fclose(fichier);

    printf("\n____________________________________________________________________________________________\n");
    printf("\n bilan: %d lignes lues, %d instructions valides, %d erreurs.\n",num_ligne, nb_ok, nb_erreurs);
    printf("\n____________________________________________________________________________________________\n");

    return 0;
}