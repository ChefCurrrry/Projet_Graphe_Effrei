/* Lecture et validation des sites, routes et fibres, sans algorithmes de graphes. */
#include "donnees.h"

#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAILLE_LIGNE_CSV 4096
#define NB_CHAMPS_MAX 5

typedef enum { CSV_SITES, CSV_ROUTES, CSV_FIBRES } TypeCsv;

typedef union {
    Site site;
    Route route;
    Fibre fibre;
} ElementCsv;

static int erreur_csv(const char *chemin, size_t ligne, const char *message) {
    fprintf(stderr, "%s:%zu: %s\n", chemin, ligne, message);
    return -1;
}

/* Lire une ligne physique en conservant sa longueur reelle, meme si elle
 * contient un octet NUL : fgets + strlen tronqueraient alors la validation. */
static int ligne_csv_lire(FILE *fichier, const char *chemin,
                         char ligne[TAILLE_LIGNE_CSV], size_t *numero_ligne) {
    int caractere = fgetc(fichier);
    if (caractere == EOF) {
        if (ferror(fichier))
            return erreur_csv(chemin, *numero_ligne, "erreur de lecture du fichier");
        return 0;
    }
    (*numero_ligne)++;
    size_t longueur = 0;
    do {
        if (caractere == '\0')
            return erreur_csv(chemin, *numero_ligne, "octet NUL interdit dans un CSV texte");
        if (longueur == TAILLE_LIGNE_CSV - 1)
            return erreur_csv(chemin, *numero_ligne, "ligne trop longue pour le tampon CSV (4096 octets)");
        ligne[longueur++] = (char)caractere;
        if (caractere == '\n')
            break;
        caractere = fgetc(fichier);
    } while (caractere != EOF);
    if (ferror(fichier))
        return erreur_csv(chemin, *numero_ligne, "erreur de lecture du fichier");
    ligne[longueur] = '\0';
    return 1;
}

/* Decoupage sur place : les champs pointent dans le tampon de la ligne.
 * Les guillemets doubles sont echappes par "" a l'interieur d'un champ cite. */
static const char *champs_csv_lire(char *ligne, char **champs, size_t nb_champs) {
    char *lecture = ligne;
    char *ecriture = ligne;

    for (size_t i = 0; i < nb_champs; i++) {
        while (isspace((unsigned char)*lecture))
            lecture++;
        champs[i] = ecriture;

        if (*lecture == '"') {
            lecture++;
            for (;;) {
                if (*lecture == '\0')
                    return "guillemet CSV non ferme (champ multiligne non accepte)";
                if (*lecture == '"') {
                    if (lecture[1] != '"') {
                        lecture++;
                        break;
                    }
                    *ecriture++ = '"';
                    lecture += 2;
                } else {
                    *ecriture++ = *lecture++;
                }
            }
            while (isspace((unsigned char)*lecture))
                lecture++;
        } else {
            while (*lecture != '\0' && *lecture != ',') {
                if (*lecture == '"')
                    return "guillemet CSV inattendu dans un champ non cite";
                *ecriture++ = *lecture++;
            }
            while (ecriture > champs[i] && isspace((unsigned char)ecriture[-1]))
                ecriture--;
        }

        char separateur = *lecture;
        if (separateur != '\0' && separateur != ',')
            return "caractere inattendu apres un champ CSV cite";
        if (separateur == ',')
            lecture++;
        *ecriture++ = '\0';

        if (i + 1 < nb_champs && separateur != ',')
            return "colonnes manquantes pour cet en-tete";
        if (i + 1 == nb_champs && separateur == ',')
            return "colonnes supplementaires pour cet en-tete";
    }
    return NULL;
}

static int coordonnee_lire(const char *texte, double minimum, double maximum, double *valeur) {
    char *fin;
    errno = 0;
    double nombre = strtod(texte, &fin);
    if (fin == texte || errno == ERANGE || !isfinite(nombre))
        return -1;
    while (isspace((unsigned char)*fin))
        fin++;
    if (*fin != '\0' || nombre < minimum || nombre > maximum)
        return -1;
    *valeur = nombre;
    return 0;
}

static const char *site_lire(char **champs, Site *site) {
    if (*champs[0] == '\0' || strlen(champs[0]) >= sizeof site->id)
        return "identifiant vide ou trop long (31 octets maximum)";
    if (*champs[1] == '\0' || strlen(champs[1]) >= sizeof site->nom)
        return "nom vide ou trop long (127 octets maximum)";
    if (*champs[2] == '\0' || strlen(champs[2]) >= sizeof site->type)
        return "type vide ou trop long (24 octets maximum)";
    if (coordonnee_lire(champs[3], -180.0, 180.0, &site->longitude) != 0)
        return "longitude invalide : nombre fini entre -180 et 180 attendu";
    if (coordonnee_lire(champs[4], -90.0, 90.0, &site->latitude) != 0)
        return "latitude invalide : nombre fini entre -90 et 90 attendu";

    strcpy(site->id, champs[0]);
    strcpy(site->nom, champs[1]);
    strcpy(site->type, champs[2]);
    return NULL;
}

static const char *extremites_lire(char **champs, const TableauSites *sites, Site **u, Site **v) {
    *u = sites_trouver(sites, champs[0]);
    *v = sites_trouver(sites, champs[1]);
    if (*u == NULL)
        return "site u inexistant";
    if (*v == NULL)
        return "site v inexistant";
    return NULL;
}

static const char *route_lire(char **champs, const TableauSites *sites, Route *route) {
    const char *erreur = extremites_lire(champs, sites, &route->u, &route->v);
    if (erreur != NULL)
        return erreur;
    if (coordonnee_lire(champs[2], 0.0, DBL_MAX, &route->temps_normal) != 0)
        return "temps_normal invalide : nombre fini non negatif attendu";
    if (coordonnee_lire(champs[3], 0.0, DBL_MAX, &route->temps_pointe) != 0)
        return "temps_pointe invalide : nombre fini non negatif attendu";
    if (strcmp(champs[4], "ouverte") == 0)
        route->statut = ROUTE_OUVERTE;
    else if (strcmp(champs[4], "fermee") == 0)
        route->statut = ROUTE_FERMEE;
    else if (strcmp(champs[4], "travaux") == 0)
        route->statut = ROUTE_TRAVAUX;
    else
        return "statut routier inconnu : ouverte, fermee ou travaux attendu";
    return NULL;
}

static const char *fibre_lire(char **champs, const TableauSites *sites, Fibre *fibre) {
    const char *erreur = extremites_lire(champs, sites, &fibre->u, &fibre->v);
    if (erreur != NULL)
        return erreur;
    if (coordonnee_lire(champs[2], 0.0, DBL_MAX, &fibre->cost) != 0)
        return "cout invalide : nombre fini non negatif attendu";
    if (strcmp(champs[3], "disponible") == 0)
        fibre->statut = FIBRE_DISPONIBLE;
    else if (strcmp(champs[3], "interdite") == 0)
        fibre->statut = FIBRE_INTERDITE;
    else if (strcmp(champs[3], "en_panne") == 0)
        fibre->statut = FIBRE_EN_PANNE;
    else if (strcmp(champs[3], "en_travaux") == 0)
        fibre->statut = FIBRE_EN_TRAVAUX;
    else
        return "statut fibre inconnu : disponible, interdite, en_panne ou en_travaux attendu";
    return NULL;
}

static size_t taille_element(TypeCsv type) {
    if (type == CSV_SITES)
        return sizeof(Site);
    if (type == CSV_ROUTES)
        return sizeof(Route);
    return sizeof(Fibre);
}

static int element_deja_present(TypeCsv type, const void *destination,
                               size_t nombre, const ElementCsv *element) {
    for (size_t i = 0; i < nombre; i++) {
        if (type == CSV_SITES) {
            const Site *sites = destination;
            if (strcmp(sites[i].id, element->site.id) == 0)
                return 1;
        } else if (type == CSV_ROUTES) {
            const Route *routes = destination;
            if (routes[i].u == element->route.u && routes[i].v == element->route.v)
                return 1;
        } else {
            const Fibre *fibres = destination;
            if ((fibres[i].u == element->fibre.u && fibres[i].v == element->fibre.v) ||
                (fibres[i].u == element->fibre.v && fibres[i].v == element->fibre.u))
                return 1;
        }
    }
    return 0;
}

/* Sans destination : compter et valider. Avec destination : remplir les cases. */
static int fichier_csv_lire(FILE *fichier, const char *chemin, TypeCsv type,
                           const TableauSites *sites, void *destination,
                           size_t capacite, size_t *nombre) {
    const char *entetes[][NB_CHAMPS_MAX] = {
        {"id", "nom", "type", "longitude", "latitude"},
        {"u", "v", "temps_normal", "temps_pointe", "statut"},
        {"u", "v", "cost", "statut", NULL}
    };
    const char *entetes_texte[] = {
        "en-tete attendu : id,nom,type,longitude,latitude",
        "en-tete attendu : u,v,temps_normal,temps_pointe,statut",
        "en-tete attendu : u,v,cost,statut"
    };
    size_t nb_champs = type == CSV_FIBRES ? 4 : 5;
    char ligne[TAILLE_LIGNE_CSV];
    size_t numero_ligne = 0;
    size_t nb_lus = 0;
    int entete_lue = 0;

    int lecture;
    while ((lecture = ligne_csv_lire(fichier, chemin, ligne, &numero_ligne)) > 0) {
        size_t longueur = strlen(ligne);
        while (longueur > 0 && (ligne[longueur - 1] == '\n' || ligne[longueur - 1] == '\r'))
            ligne[--longueur] = '\0';

        char *contenu = ligne;
        if (numero_ligne == 1 && strncmp(contenu, "\xEF\xBB\xBF", 3) == 0)
            contenu += 3;
        while (isspace((unsigned char)*contenu))
            contenu++;
        if (*contenu == '\0' || *contenu == '#')
            continue;

        char *champs[NB_CHAMPS_MAX];
        const char *erreur = champs_csv_lire(contenu, champs, nb_champs);
        if (erreur != NULL)
            return erreur_csv(chemin, numero_ligne, erreur);

        if (!entete_lue) {
            for (size_t i = 0; i < nb_champs; i++) {
                if (strcmp(champs[i], entetes[type][i]) != 0)
                    return erreur_csv(chemin, numero_ligne, entetes_texte[type]);
            }
            entete_lue = 1;
            continue;
        }

        ElementCsv element = {0};
        if (type == CSV_SITES)
            erreur = site_lire(champs, &element.site);
        else if (type == CSV_ROUTES)
            erreur = route_lire(champs, sites, &element.route);
        else
            erreur = fibre_lire(champs, sites, &element.fibre);
        if (erreur != NULL) {
            if (type == CSV_SITES)
                return erreur_csv(chemin, numero_ligne, erreur);
            fprintf(stderr, "%s:%zu: %s (u=%s, v=%s)\n",
                    chemin, numero_ligne, erreur, champs[0], champs[1]);
            return -1;
        }

        if (destination != NULL) {
            if (nb_lus >= capacite)
                return erreur_csv(chemin, numero_ligne, "le fichier a change entre les deux lectures");
            if (element_deja_present(type, destination, nb_lus, &element)) {
                if (type == CSV_SITES)
                    fprintf(stderr, "%s:%zu: identifiant de site duplique : %s\n",
                            chemin, numero_ligne, champs[0]);
                else
                    fprintf(stderr, "%s:%zu: liaison dupliquee : %s %s\n",
                            chemin, numero_ligne, champs[0], champs[1]);
                return -1;
            }
            const void *valeur;
            if (type == CSV_SITES)
                valeur = &element.site;
            else if (type == CSV_ROUTES)
                valeur = &element.route;
            else
                valeur = &element.fibre;
            memcpy((char *)destination + nb_lus * taille_element(type), valeur, taille_element(type));
        }
        if (nb_lus == SIZE_MAX)
            return erreur_csv(chemin, numero_ligne, "trop d'enregistrements pour cette machine");
        nb_lus++;
    }
    if (lecture < 0)
        return -1;
    if (ferror(fichier))
        return erreur_csv(chemin, numero_ligne, "erreur de lecture du fichier");
    if (!entete_lue)
        return erreur_csv(chemin, numero_ligne, "fichier sans en-tete CSV");
    if (destination != NULL && nb_lus != capacite)
        return erreur_csv(chemin, numero_ligne, "le fichier a change entre les deux lectures");
    *nombre = nb_lus;
    return 0;
}

static void *tableau_charger_csv(const char *chemin, const TableauSites *sites,
                                size_t *nb_elements, TypeCsv type) {
    if (nb_elements == NULL) {
        erreur_csv("(nombre)", 0, "adresse du nombre d'elements obligatoire");
        return NULL;
    }
    *nb_elements = 0;
    if (chemin == NULL || *chemin == '\0') {
        erreur_csv("(chemin)", 0, "chemin de fichier vide ou NULL");
        return NULL;
    }
    if (type != CSV_SITES &&
        (sites == NULL || (sites->nb_sites > 0 && sites->sites == NULL))) {
        erreur_csv(chemin, 0, "tableau des sites deja charges obligatoire");
        return NULL;
    }
    FILE *fichier = fopen(chemin, "rb");
    if (fichier == NULL) {
        fprintf(stderr, "%s: impossible d'ouvrir le fichier : %s\n", chemin, strerror(errno));
        return NULL;
    }

    size_t nombre = 0;
    if (fichier_csv_lire(fichier, chemin, type, sites, NULL, 0, &nombre) != 0) {
        fclose(fichier);
        return NULL;
    }
    if (fseek(fichier, 0, SEEK_SET) != 0) {
        erreur_csv(chemin, 0, "impossible de revenir au debut du fichier");
        fclose(fichier);
        return NULL;
    }
    size_t taille = taille_element(type);
    if (nombre > SIZE_MAX / taille) {
        erreur_csv(chemin, 0, "taille du tableau non representable");
        fclose(fichier);
        return NULL;
    }
    /* Une case pour n=0 distingue un fichier vide valide d'une erreur. */
    void *tableau = calloc(nombre > 0 ? nombre : 1, taille);
    if (tableau == NULL) {
        erreur_csv(chemin, 0, "allocation du tableau impossible");
        fclose(fichier);
        return NULL;
    }
    size_t nb_charges = 0;
    if (fichier_csv_lire(fichier, chemin, type, sites, tableau, nombre, &nb_charges) != 0) {
        free(tableau);
        fclose(fichier);
        return NULL;
    }
    if (fclose(fichier) != 0) {
        erreur_csv(chemin, 0, "erreur a la fermeture du fichier");
        free(tableau);
        return NULL;
    }
    *nb_elements = nb_charges;
    return tableau;
}

Site *sites_charger_csv(const char *chemin, size_t *nb_sites) {
    return tableau_charger_csv(chemin, NULL, nb_sites, CSV_SITES);
}

Route *routes_charger_csv(const char *chemin, const TableauSites *sites, size_t *nb_routes) {
    return tableau_charger_csv(chemin, sites, nb_routes, CSV_ROUTES);
}

Fibre *fibres_charger_csv(const char *chemin, const TableauSites *sites, size_t *nb_fibres) {
    return tableau_charger_csv(chemin, sites, nb_fibres, CSV_FIBRES);
}
