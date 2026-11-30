/*
 * graphe.h - Sites communs et tableaux de routes / troncons de fibre.
 * Les sites ne contiennent aucun pointeur vers leurs liaisons.
 */
#ifndef GRAPHE_H
#define GRAPHE_H

#include <stddef.h> /* size_t */

typedef struct Site {
    char id[32];
    char nom[128];
    char type[25];
    double longitude;
    double latitude;
} Site;

typedef enum {
    ROUTE_OUVERTE,
    ROUTE_FERMEE,
    ROUTE_TRAVAUX
} statut_route;

typedef struct Route {
    Site *u;
    Site *v;
    double temps_normal;
    double temps_pointe;
    statut_route statut;
} Route;

typedef enum {
    FIBRE_DISPONIBLE,
    FIBRE_INTERDITE,
    FIBRE_EN_PANNE,
    FIBRE_EN_TRAVAUX
} statut_fibre;

typedef struct Fibre {
    Site *u;
    Site *v;
    double cost;
    statut_fibre statut;
} Fibre;


typedef struct {
    /* Structure locale ; liberer ce tableau avec free() apres les graphes. */
    Site *sites;
    size_t nb_sites;
} TableauSites;

typedef struct {
    const TableauSites *sites; /* Sites communs, non possédés par ce graphe */
    /* Tableau charge depuis le CSV ; liberer avec free(). */
    Route *routes;
    size_t nb_routes;
} GrapheRoutier;

typedef struct {
    const TableauSites *sites; /* Même collection de sites */
    /* Un seul enregistrement par troncon ; liberer avec free(). */
    Fibre *fibres;
    size_t nb_fibres;
} GrapheFibre;


/* Retrouver un site par son identifiant ; NULL si absent ou argument invalide.
 * Les cases dont l'identifiant est vide ne sont pas encore remplies. */
Site *sites_trouver(const TableauSites *sites, const char *id);

/* Rechercher l'arc u -> v ; NULL si absent ou argument invalide.
 * Le sens compte. Le statut n'est pas un filtre : une route fermee existe aussi. */
Route *routier_trouver_route(
    GrapheRoutier *graphe,
    const char *id_u,
    const char *id_v
);

/* Rechercher l'arete u -- v dans les deux sens ; NULL si absente ou argument
 * invalide. Chaque troncon est stocke une seule fois, quel que soit son statut. */
Fibre *fibre_trouver_troncon(
    GrapheFibre *graphe,
    const char *id_u,
    const char *id_v
);

#endif
