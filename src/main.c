/* Point d'entree de l'application Novapolis. Les tests ont leur propre main. */
#include "donnees.h"
#include "accessibilite.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void afficher_aide(FILE *sortie, const char *programme) {
    fprintf(sortie, "Usage : %s [sites.csv [routes.csv fibre.csv]]\n", programme);
    fprintf(sortie, "Sans argument : charger les trois fichiers de data/petitGraphe/\n");
    fprintf(sortie, "Avec seulement sites.csv : charger uniquement les sites\n");
    fprintf(sortie, "Avec les reseaux : signaler les sites isoles et non atteignables\n");
}

static void afficher_liste_sites(const char *titre, const TableauSites *liste) {
    printf("%s : %zu\n", titre, liste->nb_sites);
    for (size_t i = 0; i < liste->nb_sites; i++)
        printf("  %s | %s\n", liste->sites[i].id, liste->sites[i].nom);
}

static int afficher_diagnostics(GrapheRoutier *routes, const GrapheFibre *fibres) {
    TableauSites casernes = {0};
    TableauSites isoles_routes = {0};
    TableauSites isoles_fibre = {0};
    TableauSites non_accessibles = {0};
    int resultat = -1;
    size_t nombre = routes->sites->nb_sites;
    if (nombre > SIZE_MAX / sizeof(Site))
        return -1;
    casernes.sites = malloc((nombre > 0 ? nombre : 1) * sizeof *casernes.sites);
    if (casernes.sites == NULL)
        return -1;
    for (size_t i = 0; i < nombre; i++) {
        if (strcmp(routes->sites->sites[i].type, "caserne") == 0)
            casernes.sites[casernes.nb_sites++] = routes->sites->sites[i];
    }
    isoles_routes.sites = get_sites_isoles_routier(routes, &isoles_routes.nb_sites);
    isoles_fibre.sites = get_sites_isoles_fibre(fibres, &isoles_fibre.nb_sites);
    non_accessibles.sites = get_sites_non_accessibles(casernes.sites, casernes.nb_sites,
                                                     "BFS", routes, &non_accessibles.nb_sites);
    if (isoles_routes.sites == NULL || isoles_fibre.sites == NULL ||
        non_accessibles.sites == NULL)
        goto terminer;

    printf("\nDiagnostic module 1\nCasernes de depart : %zu\n", casernes.nb_sites);
    afficher_liste_sites("Sites isoles (routes)", &isoles_routes);
    afficher_liste_sites("Sites isoles (fibre)", &isoles_fibre);
    afficher_liste_sites("Sites non atteignables depuis les casernes", &non_accessibles);
    resultat = 0;

terminer:
    free(non_accessibles.sites);
    free(isoles_fibre.sites);
    free(isoles_routes.sites);
    free(casernes.sites);
    return resultat;
}

int main(int argc, char *argv[]) {
    if (argc == 2 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
        afficher_aide(stdout, argv[0]);
        return EXIT_SUCCESS;
    }
    if (argc != 1 && argc != 2 && argc != 4) {
        afficher_aide(stderr, argv[0]);
        return EXIT_FAILURE;
    }

    const char *chemin_sites = argc >= 2 ? argv[1] : "data/petitGraphe/sites.csv";
    const char *chemin_routes = argc == 4 ? argv[2] : "data/petitGraphe/routes.csv";
    const char *chemin_fibre = argc == 4 ? argv[3] : "data/petitGraphe/fibre.csv";
    int charger_reseaux = argc == 1 || argc == 4;

    /* Initialiser la structure, puis charger et lui affecter le tableau de sites. */
    TableauSites tableau = {0};
    tableau.sites = sites_charger_csv(chemin_sites, &tableau.nb_sites);
    if (tableau.sites == NULL)
        return EXIT_FAILURE; /* Le chargeur a deja explique l'erreur. */

    GrapheRoutier routes = {0};
    GrapheFibre fibres = {0};
    routes.sites = &tableau;
    fibres.sites = &tableau;
    if (charger_reseaux) {
        routes.routes = routes_charger_csv(chemin_routes, &tableau, &routes.nb_routes);
        if (routes.routes == NULL) {
            free(tableau.sites);
            return EXIT_FAILURE;
        }
        fibres.fibres = fibres_charger_csv(chemin_fibre, &tableau, &fibres.nb_fibres);
        if (fibres.fibres == NULL) {
            free(routes.routes);
            free(tableau.sites);
            return EXIT_FAILURE;
        }
    }

    printf("Novapolis\nSites charges : %zu\n", tableau.nb_sites);
    if (charger_reseaux)
        printf("Routes chargees : %zu\nFibres chargees : %zu\n", routes.nb_routes, fibres.nb_fibres);
    for (size_t i = 0; i < tableau.nb_sites; i++) {
        const Site *site = &tableau.sites[i];
        printf("%s | %s | %s | longitude=%.6f | latitude=%.6f\n",
               site->id, site->nom, site->type, site->longitude, site->latitude);
    }

    int code_retour = EXIT_SUCCESS;
    if (charger_reseaux && afficher_diagnostics(&routes, &fibres) != 0) {
        fprintf(stderr, "Impossible de calculer le diagnostic d'accessibilite.\n");
        code_retour = EXIT_FAILURE;
    }

    /* Structures locales : liberer leurs tableaux, les liaisons avant les sites. */
    free(fibres.fibres);
    free(routes.routes);
    free(tableau.sites);
    return code_retour;
}
