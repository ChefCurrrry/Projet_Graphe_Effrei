/*
 * graphe.c - Gestion des tableaux de sites, routes et troncons de fibre.
 */
#include "graphe.h"

#include <string.h>

/* ---------- outils internes ---------- */

static int tableau_sites_valide(const TableauSites *sites) {
    return sites != NULL && (sites->nb_sites == 0 || sites->sites != NULL);
}
/* ---------- sites ---------- */
/* Recherche lineaire : O(nb_sites). Aucun site n'est cree par cette fonction. */
Site *sites_trouver(const TableauSites *sites, const char *id) {
    if (!tableau_sites_valide(sites) || id == NULL || *id == '\0' ||
        strlen(id) >= sizeof sites->sites[0].id)
        return NULL;

    for (size_t i = 0; i < sites->nb_sites; i++) {
        if (strncmp(sites->sites[i].id, id, sizeof sites->sites[i].id) == 0)
            return &sites->sites[i];
    }
    return NULL;
}

/* ---------- reseau routier oriente ---------- */

Route *routier_trouver_route(GrapheRoutier *graphe, const char *id_u, const char *id_v) {
    if (graphe == NULL || (graphe->nb_routes > 0 && graphe->routes == NULL))
        return NULL;

    Site *u = sites_trouver(graphe->sites, id_u);
    Site *v = sites_trouver(graphe->sites, id_v);
    if (u == NULL || v == NULL)
        return NULL;

    for (size_t i = 0; i < graphe->nb_routes; i++) {
        Route *route = &graphe->routes[i];
        if (route->u == u && route->v == v)
            return route;
    }
    return NULL;
}

/* ---------- reseau de fibre non oriente ---------- */

Fibre *fibre_trouver_troncon(GrapheFibre *graphe, const char *id_u, const char *id_v) {
    if (graphe == NULL || (graphe->nb_fibres > 0 && graphe->fibres == NULL))
        return NULL;

    Site *u = sites_trouver(graphe->sites, id_u);
    Site *v = sites_trouver(graphe->sites, id_v);
    if (u == NULL || v == NULL)
        return NULL;

    for (size_t i = 0; i < graphe->nb_fibres; i++) {
        Fibre *fibre = &graphe->fibres[i];
        if ((fibre->u == u && fibre->v == v) || (fibre->u == v && fibre->v == u))
            return fibre;
    }
    return NULL;
}
