/* Point d'entree de l'application Novapolis. Les tests ont leur propre main. */
#include "donnees.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void afficher_aide(FILE *sortie, const char *programme) {
    fprintf(sortie, "Usage : %s [sites.csv [routes.csv fibre.csv]]\n", programme);
    fprintf(sortie, "Sans argument : charger les trois fichiers de data/petitGraphe/\n");
    fprintf(sortie, "Avec seulement sites.csv : charger uniquement les sites\n");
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

    /* Structures locales : liberer leurs tableaux, les liaisons avant les sites. */
    free(fibres.fibres);
    free(routes.routes);
    free(tableau.sites);
    return EXIT_SUCCESS;
}
