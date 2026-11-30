/*
 * accessibilite.c - Parcours DFS du reseau routier.
 * Les resultats contiennent des copies de Site ; les routes restent inchangees.
 */
#include "accessibilite.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* DFS recursif : les deux tableaux de resultats servent aussi de marque de visite. */
int mark_reached_site_dfs(Accessibilite* accessibilite,
                            const Site* current_site,
                            const GrapheRoutier* graphe) {
    const Site *v = NULL;
    for (size_t i = 0; i < graphe->nb_routes; i++) {
        if (graphe->routes[i].u == current_site &&
            graphe->routes[i].statut != ROUTE_FERMEE) {
            if (graphe->routes[i].v == NULL) {
                continue;
            }else {
                v = graphe->routes[i].v;
                int deja_accessible = 0;
                for (size_t j = 0; j < accessibilite->nb_accessibles; j++) {
                    if (strcmp(v->id, accessibilite->sites_accessibles[j].id) == 0) {
                        deja_accessible = 1;
                        break;
                    }
                }
                if (deja_accessible)
                    continue;

                /* Retrouver la case a retirer des non-accessibles. */
                size_t position = 0;
                while (position < accessibilite->nb_non_accessibles &&
                       strcmp(accessibilite->sites_non_accessibles[position].id, v->id) != 0)
                    position++;
                if (position == accessibilite->nb_non_accessibles)
                    continue;

                accessibilite->sites_accessibles[accessibilite->nb_accessibles] = *v;
                accessibilite->nb_accessibles++;

                /* Retrait sans decalage : prendre le dernier element utilise. */
                accessibilite->nb_non_accessibles--;
                accessibilite->sites_non_accessibles[position] =
                    accessibilite->sites_non_accessibles[accessibilite->nb_non_accessibles];

                const Site *previous_site = current_site;
                current_site = v;
                mark_reached_site_dfs(accessibilite, current_site, graphe);
                current_site = previous_site;
            }
        }
    }
    return 1;
}

Accessibilite *get_accessiblite_DFS(const char *depart_id, GrapheRoutier *graphe) {
    if (graphe == NULL || graphe->sites == NULL ||
        (graphe->nb_routes > 0 && graphe->routes == NULL))
        return NULL;

    const size_t size = graphe->sites->nb_sites;
    if (size == 0 || size > SIZE_MAX / sizeof(Site) || graphe->sites->sites == NULL)
        return NULL;

    Site *depart = sites_trouver(graphe->sites, depart_id);
    if (depart == NULL)
        return NULL;

    Accessibilite *resultat = calloc(1, sizeof *resultat);
    if (resultat == NULL)
        return NULL;

    resultat->site_depart = depart;
    resultat->sites_accessibles = malloc(size * sizeof(Site));
    resultat->sites_non_accessibles = malloc(size * sizeof(Site));
    if (resultat->sites_accessibles == NULL ||
        resultat->sites_non_accessibles == NULL) {
        free(resultat->sites_accessibles);
        free(resultat->sites_non_accessibles);
        free(resultat);
        return NULL;
    }

    memcpy(resultat->sites_non_accessibles, graphe->sites->sites, size * sizeof(Site));
    /* Le depart est accessible depuis lui-meme, meme sans route sortante. */
    resultat->sites_accessibles[0] = *depart;
    resultat->nb_accessibles = 1;
    resultat->nb_non_accessibles = size - 1;
    size_t position_depart = (size_t)(depart - graphe->sites->sites);
    resultat->sites_non_accessibles[position_depart] =
        resultat->sites_non_accessibles[resultat->nb_non_accessibles];

    mark_reached_site_dfs(resultat, depart, graphe);
    return resultat;
}
