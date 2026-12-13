/*
 * tests.c - Tests des tableaux de sites et des deux reseaux.
 * Lancer : make test, ou CMake puis CTest.
 */
#include "graphe.h"
#include "graphe.h" /* Verifie aussi la protection contre les inclusions multiples. */
#include "donnees.h"
#include "accessibilite.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int nb_tests = 0, nb_echecs = 0;

#define VERIFIER(condition)                                                     \
    do {                                                                        \
        nb_tests++;                                                             \
        if (!(condition)) {                                                     \
            nb_echecs++;                                                         \
            printf("ECHEC ligne %d : %s\n", __LINE__, #condition);                \
        }                                                                       \
    } while (0)

static void *allocation_requise(void *p) {
    if (p == NULL) {
        fprintf(stderr, "Allocation necessaire aux tests impossible\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

static TableauSites sites_exemple(void) {
    const Site exemples[] = {
        {"C1", "Caserne Centre", "caserne", 2.35, 48.86},
        {"Q1", "Quartier Gare", "quartier", 2.36, 48.865},
        {"E1", "Ecole des Tilleuls", "ecole", 2.345, 48.852},
        {"Q4", "Quartier isole", "quartier", 2.4, 48.875}
    };
    TableauSites sites = {0};
    sites.nb_sites = sizeof exemples / sizeof exemples[0];
    sites.sites = allocation_requise(malloc(sizeof exemples));
    memcpy(sites.sites, exemples, sizeof exemples);
    return sites;
}

static void test_sites(void) {
    printf("Sites : structure locale et recherche par identifiant\n");
    TableauSites vide = {0};
    VERIFIER(sites_trouver(&vide, "C1") == NULL);
    VERIFIER(sites_trouver(&vide, "") == NULL);
    Site cases[2] = {0};
    TableauSites non_rempli = {cases, 2};
    VERIFIER(sites_trouver(&non_rempli, "C1") == NULL);
    VERIFIER(sites_trouver(&non_rempli, "") == NULL);

    TableauSites sites = sites_exemple();
    VERIFIER(sites_trouver(&sites, "C1") == &sites.sites[0]);
    VERIFIER(sites_trouver(&sites, "Q4") == &sites.sites[3]);
    VERIFIER(strcmp(sites_trouver(&sites, "C1")->nom, "Caserne Centre") == 0);
    VERIFIER(sites_trouver(&sites, "Caserne Centre") == NULL);
    VERIFIER(sites_trouver(&sites, "c1") == NULL);
    VERIFIER(sites_trouver(&sites, "inconnu") == NULL);
    VERIFIER(sites_trouver(&sites, NULL) == NULL);
    VERIFIER(sites_trouver(NULL, "C1") == NULL);
    VERIFIER(sites.nb_sites == 4); /* Une recherche ne cree pas un site. */

    char trop_long[33];
    memset(trop_long, 'A', sizeof trop_long - 1);
    trop_long[sizeof trop_long - 1] = '\0';
    VERIFIER(sites_trouver(&sites, trop_long) == NULL);
    memset(sites.sites[0].id, 'A', sizeof sites.sites[0].id - 1);
    sites.sites[0].id[sizeof sites.sites[0].id - 1] = '\0';
    VERIFIER(sites_trouver(&sites, sites.sites[0].id) == &sites.sites[0]);
    free(sites.sites);
}

static void test_routes(void) {
    printf("Routes : orientation, statut et cases encore vides\n");
    TableauSites sites = sites_exemple();
    GrapheRoutier graphe = {&sites, allocation_requise(calloc(3, sizeof(Route))), 3};
    Site *c1 = sites_trouver(&sites, "C1");
    Site *q1 = sites_trouver(&sites, "Q1");
    Site *e1 = sites_trouver(&sites, "E1");

    VERIFIER(graphe.sites == &sites);
    VERIFIER(graphe.nb_routes == 3);
    VERIFIER(routier_trouver_route(&graphe, "C1", "Q1") == NULL);
    for (size_t i = 0; i < graphe.nb_routes; i++) {
        VERIFIER(graphe.routes[i].u == NULL && graphe.routes[i].v == NULL);
        VERIFIER(graphe.routes[i].temps_normal == 0.0);
        VERIFIER(graphe.routes[i].temps_pointe == 0.0);
    }
    graphe.routes[0] = (Route){c1, q1, 4.0, 6.5, ROUTE_OUVERTE};
    graphe.routes[1] = (Route){q1, c1, 8.0, 12.0, ROUTE_FERMEE};
    graphe.routes[2] = (Route){e1, q1, 3.0, 5.0, ROUTE_TRAVAUX};

    VERIFIER(routier_trouver_route(&graphe, "C1", "Q1") == &graphe.routes[0]);
    VERIFIER(routier_trouver_route(&graphe, "Q1", "C1") == &graphe.routes[1]);
    VERIFIER(routier_trouver_route(&graphe, "C1", "Q1")->temps_pointe == 6.5);
    VERIFIER(routier_trouver_route(&graphe, "Q1", "C1")->statut == ROUTE_FERMEE);
    VERIFIER(routier_trouver_route(&graphe, "Q1", "E1") == NULL);
    VERIFIER(routier_trouver_route(&graphe, "C1", "C1") == NULL);
    VERIFIER(routier_trouver_route(&graphe, "Q4", "C1") == NULL);
    VERIFIER(routier_trouver_route(&graphe, "inconnu", "C1") == NULL);
    VERIFIER(routier_trouver_route(&graphe, "C1", "inconnu") == NULL);
    VERIFIER(routier_trouver_route(&graphe, NULL, "Q1") == NULL);
    VERIFIER(routier_trouver_route(&graphe, "C1", NULL) == NULL);
    VERIFIER(routier_trouver_route(NULL, "C1", "Q1") == NULL);

    free(graphe.routes);
    VERIFIER(sites_trouver(&sites, "C1") == c1); /* Les sites sont toujours vivants. */
    free(sites.sites);
}

static void test_fibres(void) {
    printf("Fibre : recherche dans les deux sens et comptage unique\n");
    TableauSites sites = sites_exemple();
    GrapheFibre graphe = {&sites, allocation_requise(calloc(3, sizeof(Fibre))), 3};
    Site *c1 = sites_trouver(&sites, "C1");
    Site *q1 = sites_trouver(&sites, "Q1");
    Site *e1 = sites_trouver(&sites, "E1");

    VERIFIER(graphe.sites == &sites);
    VERIFIER(graphe.nb_fibres == 3);
    VERIFIER(fibre_trouver_troncon(&graphe, "C1", "Q1") == NULL);
    for (size_t i = 0; i < graphe.nb_fibres; i++) {
        VERIFIER(graphe.fibres[i].u == NULL && graphe.fibres[i].v == NULL);
        VERIFIER(graphe.fibres[i].cost == 0.0);
    }
    graphe.fibres[0] = (Fibre){c1, q1, 10.5, FIBRE_DISPONIBLE};
    graphe.fibres[1] = (Fibre){q1, e1, 12.0, FIBRE_INTERDITE};
    graphe.fibres[2] = (Fibre){e1, e1, 1.0, FIBRE_EN_PANNE};

    VERIFIER(fibre_trouver_troncon(&graphe, "C1", "Q1") == &graphe.fibres[0]);
    VERIFIER(fibre_trouver_troncon(&graphe, "Q1", "C1") == &graphe.fibres[0]);
    VERIFIER(fibre_trouver_troncon(&graphe, "Q1", "C1")->cost == 10.5);
    VERIFIER(fibre_trouver_troncon(&graphe, "E1", "Q1") == &graphe.fibres[1]);
    VERIFIER(fibre_trouver_troncon(&graphe, "E1", "Q1")->statut == FIBRE_INTERDITE);
    VERIFIER(fibre_trouver_troncon(&graphe, "E1", "E1") == &graphe.fibres[2]);
    VERIFIER(graphe.nb_fibres == 3);
    VERIFIER(fibre_trouver_troncon(&graphe, "C1", "E1") == NULL);
    VERIFIER(fibre_trouver_troncon(&graphe, "Q4", "C1") == NULL);
    VERIFIER(fibre_trouver_troncon(&graphe, "inconnu", "C1") == NULL);
    VERIFIER(fibre_trouver_troncon(&graphe, "C1", "inconnu") == NULL);
    VERIFIER(fibre_trouver_troncon(&graphe, NULL, "Q1") == NULL);
    VERIFIER(fibre_trouver_troncon(&graphe, "C1", NULL) == NULL);
    VERIFIER(fibre_trouver_troncon(NULL, "C1", "Q1") == NULL);

    free(graphe.fibres);
    VERIFIER(sites_trouver(&sites, "C1") == c1);
    free(sites.sites);
}

static void test_partage_sites(void) {
    printf("Partage des sites entre les deux graphes\n");
    TableauSites sites = sites_exemple();
    GrapheRoutier routes = {&sites, allocation_requise(calloc(1, sizeof(Route))), 1};
    GrapheFibre fibres = {&sites, allocation_requise(calloc(1, sizeof(Fibre))), 1};
    Site *c1 = sites_trouver(&sites, "C1");
    Site *q1 = sites_trouver(&sites, "Q1");
    routes.routes[0] = (Route){c1, q1, 4.0, 6.0, ROUTE_OUVERTE};
    fibres.fibres[0] = (Fibre){c1, q1, 10.0, FIBRE_DISPONIBLE};

    VERIFIER(routes.sites == fibres.sites);
    VERIFIER(routes.routes[0].u == fibres.fibres[0].u);
    VERIFIER(routes.routes[0].v == fibres.fibres[0].v);
    free(routes.routes);
    VERIFIER(fibre_trouver_troncon(&fibres, "Q1", "C1") == &fibres.fibres[0]);
    free(fibres.fibres);
    VERIFIER(strcmp(sites_trouver(&sites, "Q1")->id, "Q1") == 0);
    free(sites.sites);
}

static void test_cas_limites(void) {
    printf("Collections locales vides et arguments invalides\n");
    TableauSites sites = {0};
    GrapheRoutier routes = {&sites, NULL, 0};
    GrapheFibre fibres = {&sites, NULL, 0};
    VERIFIER(sites_trouver(&sites, "C1") == NULL);
    VERIFIER(routier_trouver_route(&routes, "C1", "Q1") == NULL);
    VERIFIER(fibre_trouver_troncon(&fibres, "C1", "Q1") == NULL);

    TableauSites invalide = {NULL, 1};
    VERIFIER(sites_trouver(&invalide, "C1") == NULL);
    GrapheRoutier routes_invalides = {&sites, NULL, 1};
    GrapheFibre fibres_invalides = {&sites, NULL, 1};
    VERIFIER(routier_trouver_route(&routes_invalides, "C1", "Q1") == NULL);
    VERIFIER(fibre_trouver_troncon(&fibres_invalides, "C1", "Q1") == NULL);
}

static void test_tableau_sites_nombreux(void) {
    printf("Tableau de 1000 sites : acces par indice et recherche du dernier\n");
    TableauSites sites = {0};
    sites.nb_sites = 1000;
    sites.sites = allocation_requise(calloc(sites.nb_sites, sizeof *sites.sites));
    for (size_t i = 0; i < sites.nb_sites; i++)
        snprintf(sites.sites[i].id, sizeof sites.sites[i].id, "S%zu", i);
    VERIFIER(sites_trouver(&sites, "S0") == &sites.sites[0]);
    VERIFIER(sites_trouver(&sites, "S999") == &sites.sites[999]);
    VERIFIER(sites_trouver(&sites, "S1000") == NULL);
    free(sites.sites);
}

static void test_chargement_sites_csv(void) {
    printf("CSV : chargement du petit graphe depuis son chemin\n");
    TableauSites sites = {0};
    sites.sites = sites_charger_csv("data/petitGraphe/sites.csv", &sites.nb_sites);
    VERIFIER(sites.sites != NULL);
    if (sites.sites != NULL) {
        VERIFIER(sites.nb_sites == 9);
        Site *c1 = sites_trouver(&sites, "C1");
        Site *q1 = sites_trouver(&sites, "Q1");
        Site *q4 = sites_trouver(&sites, "Q4");
        Site *h1 = sites_trouver(&sites, "H1");
        VERIFIER(c1 != NULL && q1 != NULL && q4 != NULL);
        VERIFIER(h1 != NULL);
        if (h1 != NULL)
            VERIFIER(strcmp(h1->nom, "Hôpital Saint-Nova") == 0);
        if (c1 != NULL && q1 != NULL) {
            VERIFIER(strcmp(c1->nom, "Caserne Centre") == 0);
            VERIFIER(strcmp(c1->type, "caserne") == 0);
            VERIFIER(c1->longitude == 2.35 && c1->latitude == 48.86);
            Route liaison = {c1, q1, 4.0, 6.0, ROUTE_OUVERTE};
            GrapheRoutier graphe = {&sites, &liaison, 1};
            VERIFIER(routier_trouver_route(&graphe, "C1", "Q1") == &liaison);
        }
    }
    free(sites.sites);

    sites = (TableauSites){0};
    sites.sites = sites_charger_csv("data/tests/sites avec espaces.csv", &sites.nb_sites);
    VERIFIER(sites.sites != NULL);
    if (sites.sites != NULL) {
        VERIFIER(sites.nb_sites == 3);
        Site *c1 = sites_trouver(&sites, "C1");
        Site *q1 = sites_trouver(&sites, "Q1");
        Site *e1 = sites_trouver(&sites, "E1");
        VERIFIER(c1 != NULL && q1 != NULL && e1 != NULL);
        if (c1 != NULL && q1 != NULL && e1 != NULL) {
            VERIFIER(strcmp(c1->nom, "Caserne, Centre") == 0);
            VERIFIER(strcmp(q1->nom, "Quartier \"Gare\"") == 0);
            VERIFIER(strcmp(e1->type, "ecole") == 0);
            VERIFIER(e1->longitude == -1.25 && e1->latitude == 0.0);
        }
    }
    free(sites.sites);

    sites = (TableauSites){0};
    sites.sites = sites_charger_csv("data/tests/sites_vide.csv", &sites.nb_sites);
    VERIFIER(sites.sites != NULL);
    if (sites.sites != NULL) {
        VERIFIER(sites.nb_sites == 0);
        VERIFIER(sites_trouver(&sites, "C1") == NULL);
    }
    free(sites.sites);
}

static void test_chargement_sites_csv_invalide(void) {
    printf("CSV : fichiers invalides et chemins absents\n");
    const char *fichiers[] = {
        "data/tests/sites_doublon.csv",
        "data/tests/sites_entete_invalide.csv",
        "data/tests/sites_coordonnees_invalides.csv",
        "data/tests/sites_nombre_invalide.csv",
        "data/tests/sites_non_fini.csv",
        "data/tests/sites_colonne_manquante.csv",
        "data/tests/sites_colonne_supplementaire.csv",
        "data/tests/sites_id_vide.csv",
        "data/tests/sites_guillemet_invalide.csv",
        "data/tests/sites_nom_trop_long.csv",
        "data/tests/sites_ligne_trop_longue.csv",
        "data/tests/sites_octet_nul.csv",
        "data/tests/sites_sans_entete.csv",
        "data/tests/fichier_inexistant.csv",
        "",
        NULL
    };
    for (size_t i = 0; i < sizeof fichiers / sizeof fichiers[0]; i++) {
        size_t nb_sites = 123;
        Site *sites = sites_charger_csv(fichiers[i], &nb_sites);
        VERIFIER(sites == NULL);
        VERIFIER(nb_sites == 0);
        free(sites);
    }
    VERIFIER(sites_charger_csv("data/petitGraphe/sites.csv", NULL) == NULL);
}

static void test_retour_tableau_sites(void) {
    printf("CSV : retour Site* sans structure de gestion\n");
    size_t nombre = 0;
    Site *liste = sites_charger_csv("data/petitGraphe/sites.csv", &nombre);
    VERIFIER(liste != NULL);
    if (liste != NULL) {
        VERIFIER(nombre == 9);
        VERIFIER(strcmp(liste[0].id, "C1") == 0);
        VERIFIER(strcmp(liste[8].id, "Q4") == 0);

        /* La structure initialisee peut aussi etre une variable locale. */
        TableauSites tableau = {0};
        tableau.sites = liste;
        tableau.nb_sites = nombre;
        VERIFIER(sites_trouver(&tableau, "Q4") == &liste[8]);
    }
    free(liste); /* La structure locale n'a pas a etre liberee. */
}

static void test_chargement_liaisons_csv(void) {
    printf("CSV : routes et fibres du petit graphe, avec sites partages\n");
    TableauSites sites = {0};
    sites.sites = allocation_requise(sites_charger_csv("data/petitGraphe/sites.csv", &sites.nb_sites));
    GrapheRoutier routes = {0};
    GrapheFibre fibres = {0};
    routes.sites = &sites;
    fibres.sites = &sites;
    routes.routes = routes_charger_csv("data/petitGraphe/routes.csv", &sites, &routes.nb_routes);
    fibres.fibres = fibres_charger_csv("data/petitGraphe/fibre.csv", &sites, &fibres.nb_fibres);
    VERIFIER(routes.routes != NULL);
    VERIFIER(fibres.fibres != NULL);
    if (routes.routes != NULL && fibres.fibres != NULL) {
        VERIFIER(routes.nb_routes == 18);
        VERIFIER(fibres.nb_fibres == 10);
        Route *route = routier_trouver_route(&routes, "C1", "Q1");
        Fibre *fibre = fibre_trouver_troncon(&fibres, "Q1", "C1");
        VERIFIER(route != NULL && fibre != NULL);
        if (route != NULL && fibre != NULL) {
            VERIFIER(route->u == sites_trouver(&sites, "C1"));
            VERIFIER(route->u == fibre->u && route->v == fibre->v);
            VERIFIER(route->temps_normal == 4.0 && route->temps_pointe == 6.0);
            VERIFIER(fibre->cost == 10.0);
        }
        route = routier_trouver_route(&routes, "Q3", "C2");
        fibre = fibre_trouver_troncon(&fibres, "Q3", "Q1");
        VERIFIER(route != NULL && route->statut == ROUTE_TRAVAUX);
        VERIFIER(fibre != NULL && fibre->statut == FIBRE_INTERDITE);
        VERIFIER(routier_trouver_route(&routes, "C1", "Q4") == NULL);
        for (size_t i = 0; i < routes.nb_routes; i++) {
            VERIFIER(sites_trouver(&sites, routes.routes[i].u->id) == routes.routes[i].u);
            VERIFIER(sites_trouver(&sites, routes.routes[i].v->id) == routes.routes[i].v);
        }
    }
    free(routes.routes);
    VERIFIER(sites_trouver(&sites, "C1") != NULL);
    free(fibres.fibres);

    routes.routes = routes_charger_csv("data/tests/routes_etats.csv", &sites, &routes.nb_routes);
    fibres.fibres = fibres_charger_csv("data/tests/fibres_etats.csv", &sites, &fibres.nb_fibres);
    VERIFIER(routes.routes != NULL);
    VERIFIER(fibres.fibres != NULL);
    if (routes.routes != NULL && fibres.fibres != NULL) {
        VERIFIER(routes.nb_routes == 3 && fibres.nb_fibres == 4);
        VERIFIER(routes.routes[0].temps_normal == 4.5 && routes.routes[0].temps_pointe == 6.5);
        VERIFIER(routes.routes[0].statut == ROUTE_OUVERTE);
        VERIFIER(routes.routes[1].statut == ROUTE_FERMEE && routes.routes[1].temps_normal == 0.0);
        VERIFIER(routes.routes[2].statut == ROUTE_TRAVAUX);
        VERIFIER(routier_trouver_route(&routes, "C1", "Q1") != routier_trouver_route(&routes, "Q1", "C1"));
        VERIFIER(fibres.fibres[0].statut == FIBRE_DISPONIBLE && fibres.fibres[0].cost == 10.5);
        VERIFIER(fibres.fibres[1].statut == FIBRE_INTERDITE);
        VERIFIER(fibres.fibres[2].statut == FIBRE_EN_PANNE && fibres.fibres[2].cost == 0.0);
        VERIFIER(fibres.fibres[3].statut == FIBRE_EN_TRAVAUX);
        VERIFIER(fibre_trouver_troncon(&fibres, "Q1", "C1") == &fibres.fibres[0]);
    }
    free(fibres.fibres);
    free(routes.routes);
    free(sites.sites);

    TableauSites vide = {0};
    size_t nombre = 99;
    Route *r = routes_charger_csv("data/tests/routes_vide.csv", &vide, &nombre);
    VERIFIER(r != NULL && nombre == 0);
    free(r);
    nombre = 99;
    Fibre *f = fibres_charger_csv("data/tests/fibres_vide.csv", &vide, &nombre);
    VERIFIER(f != NULL && nombre == 0);
    free(f);
}

static void test_liaisons_csv_invalides(void) {
    printf("CSV : rejeter les sites inconnus, doublons, poids et statuts invalides\n");
    TableauSites sites = sites_exemple();
    const char *routes_invalides[] = {
        "data/tests/routes_site_inconnu.csv", "data/tests/routes_doublon.csv",
        "data/tests/routes_temps_invalide.csv", "data/tests/routes_statut_invalide.csv",
        "data/tests/routes_colonnes_invalides.csv", "data/tests/fibres_etats.csv",
        "data/tests/fichier_inexistant.csv", "", NULL
    };
    const char *fibres_invalides[] = {
        "data/tests/fibres_site_inconnu.csv", "data/tests/fibres_doublon.csv",
        "data/tests/fibres_cout_invalide.csv", "data/tests/fibres_statut_invalide.csv",
        "data/tests/fibres_colonnes_invalides.csv", "data/tests/routes_etats.csv",
        "data/tests/fichier_inexistant.csv", "", NULL
    };
    for (size_t i = 0; i < sizeof routes_invalides / sizeof routes_invalides[0]; i++) {
        size_t nombre = 99;
        Route *routes = routes_charger_csv(routes_invalides[i], &sites, &nombre);
        VERIFIER(routes == NULL);
        VERIFIER(nombre == 0);
        free(routes);
    }
    for (size_t i = 0; i < sizeof fibres_invalides / sizeof fibres_invalides[0]; i++) {
        size_t nombre = 99;
        Fibre *fibres = fibres_charger_csv(fibres_invalides[i], &sites, &nombre);
        VERIFIER(fibres == NULL);
        VERIFIER(nombre == 0);
        free(fibres);
    }
    size_t nombre = 99;
    VERIFIER(routes_charger_csv("data/tests/routes_etats.csv", NULL, &nombre) == NULL);
    VERIFIER(nombre == 0);
    nombre = 99;
    VERIFIER(fibres_charger_csv("data/tests/fibres_etats.csv", NULL, &nombre) == NULL);
    VERIFIER(nombre == 0);
    TableauSites invalide = {NULL, 1};
    VERIFIER(routes_charger_csv("data/tests/routes_etats.csv", &invalide, &nombre) == NULL);
    VERIFIER(fibres_charger_csv("data/tests/fibres_etats.csv", &invalide, &nombre) == NULL);
    VERIFIER(routes_charger_csv("data/tests/routes_etats.csv", &sites, NULL) == NULL);
    VERIFIER(fibres_charger_csv("data/tests/fibres_etats.csv", &sites, NULL) == NULL);
    VERIFIER(sites.nb_sites == 4 && sites_trouver(&sites, "C1") != NULL);
    free(sites.sites);
}

static void dfs_resultat_liberer(Accessibilite *resultat) {
    if (resultat == NULL)
        return;
    free(resultat->sites_accessibles);
    free(resultat->sites_non_accessibles);
    free(resultat);
}

static int dfs_contient(const Site *sites, size_t nombre, const char *id) {
    for (size_t i = 0; i < nombre; i++) {
        if (strcmp(sites[i].id, id) == 0)
            return 1;
    }
    return 0;
}

static void test_dfs_regressions(void) {
    printf("DFS : depart, branches, cycle, fermeture et route incomplete\n");
    Site lieux[] = {
        {"C1", "Caserne", "caserne", 0, 0},
        {"A", "A", "quartier", 0, 0},
        {"B", "B", "quartier", 0, 0},
        {"D", "D", "quartier", 0, 0},
        {"X", "X", "quartier", 0, 0}
    };
    TableauSites sites = {lieux, 5};
    Route liaisons[] = {
        {&lieux[0], &lieux[1], 1, 1, ROUTE_OUVERTE},
        {&lieux[1], &lieux[0], 1, 1, ROUTE_OUVERTE},
        {&lieux[1], &lieux[3], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], NULL, 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &lieux[2], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &lieux[4], 1, 1, ROUTE_FERMEE},
        {&lieux[4], &lieux[0], 1, 1, ROUTE_OUVERTE},
        {&lieux[3], &lieux[3], 1, 1, ROUTE_OUVERTE}
    };
    GrapheRoutier graphe = {&sites, liaisons, sizeof liaisons / sizeof liaisons[0]};
    Site avant[5];
    memcpy(avant, lieux, sizeof lieux);
    Accessibilite *r = get_accessiblite_DFS("C1", &graphe);
    VERIFIER(r != NULL);
    if (r != NULL) {
        VERIFIER(r->site_depart == &lieux[0]);
        VERIFIER(r->nb_accessibles == 4 && r->nb_non_accessibles == 1);
        const char *ordre[] = {"C1", "A", "D", "B"};
        if (r->nb_accessibles == 4) {
            for (size_t i = 0; i < 4; i++)
                VERIFIER(strcmp(r->sites_accessibles[i].id, ordre[i]) == 0);
        }
        VERIFIER(dfs_contient(r->sites_non_accessibles, r->nb_non_accessibles, "X"));
        for (size_t i = 0; i < sites.nb_sites; i++) {
            VERIFIER(dfs_contient(r->sites_accessibles, r->nb_accessibles, lieux[i].id) +
                     dfs_contient(r->sites_non_accessibles, r->nb_non_accessibles, lieux[i].id) == 1);
        }
    }
    dfs_resultat_liberer(r);
    VERIFIER(memcmp(avant, lieux, sizeof lieux) == 0);
    VERIFIER(liaisons[5].statut == ROUTE_FERMEE);

    liaisons[5].statut = ROUTE_TRAVAUX;
    r = get_accessiblite_DFS("C1", &graphe);
    VERIFIER(r != NULL);
    if (r != NULL)
        VERIFIER(r->nb_accessibles == 5 && r->nb_non_accessibles == 0);
    dfs_resultat_liberer(r);

    GrapheRoutier sans_route = {&sites, NULL, 0};
    r = get_accessiblite_DFS("A", &sans_route);
    VERIFIER(r != NULL);
    if (r != NULL) {
        VERIFIER(r->nb_accessibles == 1 && r->nb_non_accessibles == 4);
        VERIFIER(strcmp(r->sites_accessibles[0].id, "A") == 0);
        VERIFIER(!dfs_contient(r->sites_non_accessibles, r->nb_non_accessibles, "A"));
    }
    dfs_resultat_liberer(r);
    VERIFIER(get_accessiblite_DFS("absent", &graphe) == NULL);
    VERIFIER(get_accessiblite_DFS(NULL, &graphe) == NULL);
    VERIFIER(get_accessiblite_DFS("C1", NULL) == NULL);
    GrapheRoutier invalide = {&sites, NULL, 1};
    VERIFIER(get_accessiblite_DFS("C1", &invalide) == NULL);
    TableauSites vide = {0};
    invalide = (GrapheRoutier){&vide, NULL, 0};
    VERIFIER(get_accessiblite_DFS("C1", &invalide) == NULL);
}

static void test_bfs_regressions(void) {
    printf("BFS : niveaux, cycles, fermeture et depart isole\n");
    Site lieux[] = {
        {"C1", "Caserne", "caserne", 0, 0},
        {"A", "A", "quartier", 0, 0},
        {"B", "B", "quartier", 0, 0},
        {"C", "C", "quartier", 0, 0},
        {"D", "D", "quartier", 0, 0},
        {"X", "X", "quartier", 0, 0}
    };
    TableauSites sites = {lieux, 6};
    Route liaisons[] = {
        {&lieux[0], &lieux[1], 10, 10, ROUTE_OUVERTE},
        {&lieux[1], &lieux[3], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], NULL, 1, 1, ROUTE_OUVERTE},
        {NULL, &lieux[5], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &lieux[2], 1, 1, ROUTE_OUVERTE},
        {&lieux[2], &lieux[4], 1, 1, ROUTE_TRAVAUX},
        {&lieux[2], &lieux[3], 1, 1, ROUTE_OUVERTE},
        {&lieux[3], &lieux[0], 1, 1, ROUTE_OUVERTE},
        {&lieux[4], &lieux[4], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &lieux[5], 1, 1, ROUTE_FERMEE},
        {&lieux[5], &lieux[0], 1, 1, ROUTE_OUVERTE}
    };
    GrapheRoutier graphe = {&sites, liaisons, sizeof liaisons / sizeof liaisons[0]};
    Site sites_avant[6];
    Route routes_avant[sizeof liaisons / sizeof liaisons[0]];
    memcpy(sites_avant, lieux, sizeof lieux);
    memcpy(routes_avant, liaisons, sizeof liaisons);
    Accessibilite *r = get_accessiblite_BFS("C1", &graphe);
    VERIFIER(r != NULL);
    if (r != NULL) {
        VERIFIER(r->site_depart == &lieux[0]);
        VERIFIER(r->nb_accessibles == 5 && r->nb_non_accessibles == 1);
        const char *ordre[] = {"C1", "A", "B", "C", "D"};
        if (r->nb_accessibles == 5) {
            for (size_t i = 0; i < 5; i++)
                VERIFIER(strcmp(r->sites_accessibles[i].id, ordre[i]) == 0);
        }
        for (size_t i = 0; i < sites.nb_sites; i++) {
            VERIFIER(dfs_contient(r->sites_accessibles, r->nb_accessibles, lieux[i].id) +
                     dfs_contient(r->sites_non_accessibles, r->nb_non_accessibles, lieux[i].id) == 1);
        }
        VERIFIER(dfs_contient(r->sites_non_accessibles, r->nb_non_accessibles, "X"));
        /* Les resultats sont des copies, et non le tableau partage. */
        r->sites_accessibles[0].longitude = 42;
    }
    dfs_resultat_liberer(r);
    VERIFIER(memcmp(sites_avant, lieux, sizeof lieux) == 0);
    VERIFIER(memcmp(routes_avant, liaisons, sizeof liaisons) == 0);

    GrapheRoutier sans_route = {&sites, NULL, 0};
    r = get_accessiblite_BFS("X", &sans_route);
    VERIFIER(r != NULL);
    if (r != NULL) {
        VERIFIER(r->nb_accessibles == 1 && r->nb_non_accessibles == 5);
        VERIFIER(r->site_depart == &lieux[5]);
        VERIFIER(strcmp(r->sites_accessibles[0].id, "X") == 0);
        VERIFIER(!dfs_contient(r->sites_non_accessibles, r->nb_non_accessibles, "X"));
    }
    dfs_resultat_liberer(r);
    /* Les arcs entrants seuls ne rendent pas les sites accessibles. */
    r = get_accessiblite_BFS("D", &graphe);
    VERIFIER(r != NULL);
    if (r != NULL)
        VERIFIER(r->nb_accessibles == 1 && r->nb_non_accessibles == 5);
    dfs_resultat_liberer(r);

    VERIFIER(get_accessiblite_BFS("absent", &graphe) == NULL);
    VERIFIER(get_accessiblite_BFS(NULL, &graphe) == NULL);
    VERIFIER(get_accessiblite_BFS("", &graphe) == NULL);
    VERIFIER(get_accessiblite_BFS("C1", NULL) == NULL);
    GrapheRoutier invalide = {&sites, NULL, 1};
    VERIFIER(get_accessiblite_BFS("C1", &invalide) == NULL);
    invalide = (GrapheRoutier){NULL, NULL, 0};
    VERIFIER(get_accessiblite_BFS("C1", &invalide) == NULL);
    TableauSites vide = {0};
    invalide = (GrapheRoutier){&vide, NULL, 0};
    VERIFIER(get_accessiblite_BFS("C1", &invalide) == NULL);
    TableauSites sans_tableau = {NULL, 1};
    invalide.sites = &sans_tableau;
    VERIFIER(get_accessiblite_BFS("C1", &invalide) == NULL);
}

static void test_accessibilite_casernes(void) {
    printf("Casernes : union BFS/DFS, doublons, ilots et arguments invalides\n");
    Site lieux[] = {
        {"C1", "Caserne 1", "caserne", 0, 0},
        {"C2", "Caserne 2", "caserne", 0, 0},
        {"C3", "Caserne isolee", "caserne", 0, 0},
        {"A", "A", "quartier", 0, 0},
        {"B", "B", "quartier", 0, 0},
        {"D", "D", "quartier", 0, 0},
        {"E", "E", "quartier", 0, 0},
        {"X", "X", "quartier", 0, 0}
    };
    TableauSites sites = {lieux, 8};
    Route liaisons[] = {
        {&lieux[0], &lieux[3], 1, 1, ROUTE_OUVERTE},
        {&lieux[3], &lieux[5], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &lieux[4], 1, 1, ROUTE_OUVERTE},
        {&lieux[1], &lieux[4], 1, 1, ROUTE_OUVERTE},
        {&lieux[1], &lieux[6], 1, 1, ROUTE_TRAVAUX},
        {&lieux[5], &lieux[0], 1, 1, ROUTE_OUVERTE},
        {&lieux[4], &lieux[4], 1, 1, ROUTE_OUVERTE},
        {&lieux[1], &lieux[7], 1, 1, ROUTE_FERMEE}
    };
    GrapheRoutier graphe = {&sites, liaisons, sizeof liaisons / sizeof liaisons[0]};
    Site copies[] = {lieux[0], lieux[1], lieux[0], lieux[2]};
    const char *methodes[] = {"BFS", "DFS"};
    for (size_t m = 0; m < 2; m++) {
        TableauSites r = {0};
        r.sites = get_sites_accessibles(copies, 1, methodes[m], &graphe, &r.nb_sites);
        VERIFIER(r.sites != NULL && r.nb_sites == 4);
        if (r.sites != NULL && r.nb_sites == 4) {
            const char *ordre_bfs[] = {"C1", "A", "B", "D"};
            const char *ordre_dfs[] = {"C1", "A", "D", "B"};
            const char **ordre = m == 0 ? ordre_bfs : ordre_dfs;
            for (size_t i = 0; i < 4; i++)
                VERIFIER(strcmp(r.sites[i].id, ordre[i]) == 0);
            VERIFIER(!dfs_contient(r.sites, r.nb_sites, "C2"));
        }
        free(r.sites);
        r.sites = get_sites_accessibles(copies, 4, methodes[m], &graphe, &r.nb_sites);
        VERIFIER(r.sites != NULL && r.nb_sites == 7);
        if (r.sites != NULL && r.nb_sites == 7) {
            for (size_t i = 0; i < 7; i++)
                VERIFIER(dfs_contient(r.sites, r.nb_sites, lieux[i].id));
            VERIFIER(!dfs_contient(r.sites, r.nb_sites, "X"));
            for (size_t i = 0; i < r.nb_sites; i++) {
                for (size_t j = i + 1; j < r.nb_sites; j++)
                    VERIFIER(strcmp(r.sites[i].id, r.sites[j].id) != 0);
            }
            r.sites[0].longitude = 42;
            VERIFIER(lieux[0].longitude == 0 && copies[0].longitude == 0);
        }
        free(r.sites);
        r.sites = get_sites_accessibles(NULL, 0, methodes[m], &graphe, &r.nb_sites);
        VERIFIER(r.sites != NULL && r.nb_sites == 0);
        free(r.sites);
    }

    const char *methodes_invalides[] = {NULL, "", "bfs", "Dijkstra"};
    for (size_t i = 0; i < 4; i++) {
        TableauSites r = {NULL, 99};
        r.sites = get_sites_accessibles(copies, 4, methodes_invalides[i], &graphe, &r.nb_sites);
        VERIFIER(r.sites == NULL && r.nb_sites == 0);
        free(r.sites);
    }
    TableauSites r = {NULL, 99};
    r.sites = get_sites_accessibles(NULL, 1, "BFS", &graphe, &r.nb_sites);
    VERIFIER(r.sites == NULL && r.nb_sites == 0);
    free(r.sites);
    /* Une mauvaise caserne doit invalider toute la requete. */
    VERIFIER(get_sites_accessibles(copies, 4, "BFS", &graphe, NULL) == NULL);
    Site invalides[] = {lieux[3], {.id = "absent"}, {.id = ""}};
    memset(invalides[2].id, 'x', sizeof invalides[2].id);
    for (size_t i = 0; i < 3; i++) {
        copies[1] = invalides[i];
        r.nb_sites = 99;
        r.sites = get_sites_accessibles(copies, 2, "DFS", &graphe, &r.nb_sites);
        VERIFIER(r.sites == NULL && r.nb_sites == 0);
        free(r.sites);
    }
    copies[1] = lieux[1];
    TableauSites manquants = {NULL, 1};
    TableauSites vide = {0};
    GrapheRoutier invalide = {&sites, NULL, 1};
    GrapheRoutier sans_sites = {NULL, NULL, 0};
    GrapheRoutier sans_tableau = {&manquants, NULL, 0};
    GrapheRoutier *graphes_invalides[] = {NULL, &sans_sites, &sans_tableau, &invalide};
    for (size_t i = 0; i < 4; i++) {
        r.nb_sites = 99;
        r.sites = get_sites_accessibles(copies, 4, "BFS", graphes_invalides[i], &r.nb_sites);
        VERIFIER(r.sites == NULL && r.nb_sites == 0);
        free(r.sites);
    }
    invalide = (GrapheRoutier){&vide, NULL, 0};
    r.sites = get_sites_accessibles(NULL, 0, "BFS", &invalide, &r.nb_sites);
    VERIFIER(r.sites != NULL && r.nb_sites == 0);
    free(r.sites);
    r.sites = get_sites_accessibles(copies, 4, "BFS", &invalide, &r.nb_sites);
    VERIFIER(r.sites == NULL && r.nb_sites == 0);
    free(r.sites);
}

static void test_parcours_donnees_et_chaine(void) {
    printf("DFS et BFS : petit graphe et chaine de 1000 sites\n");
    TableauSites sites = {0};
    sites.sites = allocation_requise(sites_charger_csv("data/petitGraphe/sites.csv", &sites.nb_sites));
    GrapheRoutier graphe = {&sites, NULL, 0};
    graphe.routes = allocation_requise(routes_charger_csv("data/petitGraphe/routes.csv", &sites, &graphe.nb_routes));
    size_t nb_itineraire = 0;
    Site *itineraire = get_itineraire_min_arcs("C1", "T1", &graphe, &nb_itineraire);
    VERIFIER(itineraire != NULL && nb_itineraire == 4);
    if (itineraire != NULL && nb_itineraire == 4) {
        const char *attendu[] = {"C1", "Q1", "Q3", "T1"};
        for (size_t i = 0; i < nb_itineraire; i++)
            VERIFIER(strcmp(itineraire[i].id, attendu[i]) == 0);
    }
    free(itineraire);
    itineraire = get_itineraire_min_arcs("C1", "Q4", &graphe, &nb_itineraire);
    VERIFIER(itineraire == NULL && nb_itineraire == 0);
    free(itineraire);
    VERIFIER(detecter_cycle_oriente(&graphe) == 1);
    Accessibilite *r = get_accessiblite_DFS("C1", &graphe);
    VERIFIER(r != NULL);
    if (r != NULL) {
        VERIFIER(r->nb_accessibles == 8 && r->nb_non_accessibles == 1);
        VERIFIER(dfs_contient(r->sites_accessibles, r->nb_accessibles, "C2"));
        VERIFIER(dfs_contient(r->sites_non_accessibles, r->nb_non_accessibles, "Q4"));
    }
    dfs_resultat_liberer(r);
    r = get_accessiblite_BFS("C1", &graphe);
    VERIFIER(r != NULL);
    if (r != NULL) {
        VERIFIER(r->nb_accessibles == 8 && r->nb_non_accessibles == 1);
        VERIFIER(dfs_contient(r->sites_accessibles, r->nb_accessibles, "C2"));
        VERIFIER(dfs_contient(r->sites_non_accessibles, r->nb_non_accessibles, "Q4"));
    }
    dfs_resultat_liberer(r);
    Site casernes_copies[] = {*sites_trouver(&sites, "C1"), *sites_trouver(&sites, "C2")};
    const char *methodes[] = {"BFS", "DFS"};
    for (size_t i = 0; i < 2; i++) {
        TableauSites accessibles = {0};
        accessibles.sites = get_sites_accessibles(casernes_copies, 2, methodes[i],
                                                  &graphe, &accessibles.nb_sites);
        VERIFIER(accessibles.sites != NULL && accessibles.nb_sites == 8);
        if (accessibles.sites != NULL) {
            VERIFIER(dfs_contient(accessibles.sites, accessibles.nb_sites, "C1"));
            VERIFIER(dfs_contient(accessibles.sites, accessibles.nb_sites, "C2"));
            VERIFIER(!dfs_contient(accessibles.sites, accessibles.nb_sites, "Q4"));
        }
        free(accessibles.sites);
    }
    free(graphe.routes);
    free(sites.sites);
    sites.nb_sites = 1000;
    sites.sites = allocation_requise(calloc(sites.nb_sites, sizeof(Site)));
    graphe.routes = allocation_requise(calloc(999, sizeof(Route)));
    graphe.nb_routes = 999;
    for (size_t i = 0; i < 1000; i++) {
        snprintf(sites.sites[i].id, sizeof sites.sites[i].id, "S%zu", i);
        if (i > 0)
            graphe.routes[i - 1] = (Route){&sites.sites[i - 1], &sites.sites[i], 1, 1, ROUTE_OUVERTE};
    }
    r = get_accessiblite_DFS("S0", &graphe);
    VERIFIER(r != NULL);
    if (r != NULL) {
        VERIFIER(r->nb_accessibles == 1000 && r->nb_non_accessibles == 0);
        if (r->nb_accessibles == 1000)
            VERIFIER(strcmp(r->sites_accessibles[999].id, "S999") == 0);
    }
    dfs_resultat_liberer(r);
    r = get_accessiblite_BFS("S0", &graphe);
    VERIFIER(r != NULL);
    if (r != NULL) {
        VERIFIER(r->nb_accessibles == 1000 && r->nb_non_accessibles == 0);
        if (r->nb_accessibles == 1000)
            VERIFIER(strcmp(r->sites_accessibles[999].id, "S999") == 0);
    }
    dfs_resultat_liberer(r);
    itineraire = get_itineraire_min_arcs("S0", "S999", &graphe, &nb_itineraire);
    VERIFIER(itineraire != NULL && nb_itineraire == 1000);
    if (itineraire != NULL && nb_itineraire == 1000) {
        int ordre_correct = 1;
        for (size_t i = 0; i < nb_itineraire; i++) {
            if (strcmp(itineraire[i].id, sites.sites[i].id) != 0)
                ordre_correct = 0;
        }
        VERIFIER(ordre_correct);
    }
    free(itineraire);
    itineraire = get_itineraire_min_arcs("S999", "S0", &graphe, &nb_itineraire);
    VERIFIER(itineraire == NULL && nb_itineraire == 0);
    free(itineraire);
    VERIFIER(detecter_cycle_oriente(&graphe) == 0);
    graphe.routes[998].v = &sites.sites[0];
    VERIFIER(detecter_cycle_oriente(&graphe) == 1);
    free(graphe.routes);
    free(sites.sites);
}

static void test_composantes_fibre(void) {
    printf("Fibre : composantes non orientees, cycles, statuts et sites isoles\n");
    Site lieux[] = {
        {.id = "A"}, {.id = "B"}, {.id = "C"},
        {.id = "D"}, {.id = "E"}, {.id = "F"}
    };
    TableauSites sites = {lieux, 6};
    Fibre liaisons[] = {
        {&lieux[1], &lieux[0], 1, FIBRE_DISPONIBLE},
        {&lieux[2], &lieux[1], 1, FIBRE_DISPONIBLE},
        {&lieux[0], &lieux[2], 1, FIBRE_DISPONIBLE},
        {&lieux[4], &lieux[3], 1, FIBRE_DISPONIBLE},
        {&lieux[1], &lieux[1], 1, FIBRE_DISPONIBLE},
        {&lieux[1], &lieux[0], 2, FIBRE_DISPONIBLE},
        {&lieux[2], &lieux[3], 1, FIBRE_INTERDITE},
        {&lieux[4], &lieux[5], 1, FIBRE_EN_PANNE},
        {&lieux[0], &lieux[5], 1, FIBRE_EN_TRAVAUX}
    };
    GrapheFibre graphe = {&sites, liaisons, sizeof liaisons / sizeof liaisons[0]};
    Site sites_avant[6];
    Fibre fibres_avant[sizeof liaisons / sizeof liaisons[0]];
    memcpy(sites_avant, lieux, sizeof lieux);
    memcpy(fibres_avant, liaisons, sizeof liaisons);
    size_t nombre = 99;
    TableauSites *composantes = get_composantes_connexes(&graphe, &nombre);
    VERIFIER(composantes != NULL && nombre == 3);
    if (composantes != NULL && nombre == 3) {
        VERIFIER(composantes[0].nb_sites == 3);
        VERIFIER(composantes[1].nb_sites == 2);
        VERIFIER(composantes[2].nb_sites == 1);
        for (size_t i = 0; i < 6; i++) {
            size_t occurrences = 0;
            for (size_t j = 0; j < nombre; j++)
                occurrences += dfs_contient(composantes[j].sites, composantes[j].nb_sites, lieux[i].id);
            VERIFIER(occurrences == 1);
        }
        VERIFIER(dfs_contient(composantes[0].sites, composantes[0].nb_sites, "A"));
        VERIFIER(dfs_contient(composantes[0].sites, composantes[0].nb_sites, "B"));
        VERIFIER(dfs_contient(composantes[0].sites, composantes[0].nb_sites, "C"));
        VERIFIER(dfs_contient(composantes[1].sites, composantes[1].nb_sites, "D"));
        VERIFIER(dfs_contient(composantes[1].sites, composantes[1].nb_sites, "E"));
        VERIFIER(strcmp(composantes[2].sites[0].id, "F") == 0);
        composantes[0].sites[0].longitude = 42;
    }
    composantes_connexes_liberer(composantes, nombre);
    VERIFIER(memcmp(sites_avant, lieux, sizeof lieux) == 0);
    VERIFIER(memcmp(fibres_avant, liaisons, sizeof liaisons) == 0);

    liaisons[6].statut = FIBRE_DISPONIBLE;
    composantes = get_composantes_connexes(&graphe, &nombre);
    VERIFIER(composantes != NULL && nombre == 2);
    if (composantes != NULL && nombre == 2)
        VERIFIER(composantes[0].nb_sites == 5 && composantes[1].nb_sites == 1);
    composantes_connexes_liberer(composantes, nombre);
    liaisons[7].statut = FIBRE_DISPONIBLE;
    composantes = get_composantes_connexes(&graphe, &nombre);
    VERIFIER(composantes != NULL && nombre == 1);
    if (composantes != NULL && nombre == 1)
        VERIFIER(composantes[0].nb_sites == 6);
    composantes_connexes_liberer(composantes, nombre);

    graphe = (GrapheFibre){&sites, NULL, 0};
    composantes = get_composantes_connexes(&graphe, &nombre);
    VERIFIER(composantes != NULL && nombre == 6);
    if (composantes != NULL && nombre == 6) {
        for (size_t i = 0; i < nombre; i++) {
            VERIFIER(composantes[i].nb_sites == 1);
            VERIFIER(strcmp(composantes[i].sites[0].id, lieux[i].id) == 0);
        }
    }
    composantes_connexes_liberer(composantes, nombre);
    TableauSites un_site = {lieux, 1};
    graphe.sites = &un_site;
    composantes = get_composantes_connexes(&graphe, &nombre);
    VERIFIER(composantes != NULL && nombre == 1);
    if (composantes != NULL && nombre == 1)
        VERIFIER(composantes[0].nb_sites == 1 && strcmp(composantes[0].sites[0].id, "A") == 0);
    composantes_connexes_liberer(composantes, nombre);
}

static void test_composantes_fibre_arguments(void) {
    printf("Fibre : graphe vide et arguments invalides\n");
    TableauSites vide = {0};
    GrapheFibre graphe = {&vide, NULL, 0};
    size_t nombre = 99;
    TableauSites *composantes = get_composantes_connexes(&graphe, &nombre);
    VERIFIER(composantes != NULL && nombre == 0);
    composantes_connexes_liberer(composantes, nombre);
    composantes_connexes_liberer(NULL, 0);
    VERIFIER(get_composantes_connexes(&graphe, NULL) == NULL);

    Site site = {.id = "A"};
    Site copie = site;
    TableauSites sites = {&site, 1};
    TableauSites sans_tableau = {NULL, 1};
    TableauSites trop_grand = {&site, SIZE_MAX};
    Fibre sans_extremite = {&site, NULL, 1, FIBRE_DISPONIBLE};
    Fibre etrangere = {&site, &copie, 1, FIBRE_DISPONIBLE};
    GrapheFibre invalides[] = {
        {NULL, NULL, 0}, {&sans_tableau, NULL, 0}, {&sites, NULL, 1},
        {&trop_grand, NULL, 0}, {&sites, &sans_extremite, 1},
        {&sites, &etrangere, 1}, {&vide, &etrangere, 1},
        {&sites, &etrangere, SIZE_MAX}
    };
    for (size_t i = 0; i < sizeof invalides / sizeof invalides[0]; i++) {
        nombre = 99;
        composantes = get_composantes_connexes(&invalides[i], &nombre);
        VERIFIER(composantes == NULL && nombre == 0);
        composantes_connexes_liberer(composantes, nombre);
    }
    nombre = 99;
    composantes = get_composantes_connexes(NULL, &nombre);
    VERIFIER(composantes == NULL && nombre == 0);
    composantes_connexes_liberer(composantes, nombre);
}

static void test_composantes_fibre_csv_et_taille(void) {
    printf("Fibre : petit CSV, chaine et 1000 sites isoles\n");
    TableauSites sites = {0};
    sites.sites = allocation_requise(sites_charger_csv("data/petitGraphe/sites.csv", &sites.nb_sites));
    GrapheFibre graphe = {&sites, NULL, 0};
    graphe.fibres = allocation_requise(fibres_charger_csv("data/petitGraphe/fibre.csv", &sites, &graphe.nb_fibres));
    size_t nombre = 0;
    TableauSites *composantes = get_composantes_connexes(&graphe, &nombre);
    /* Les resultats doivent survivre a la liberation du graphe original. */
    free(graphe.fibres);
    free(sites.sites);
    VERIFIER(composantes != NULL && nombre == 2);
    if (composantes != NULL && nombre == 2) {
        VERIFIER(composantes[0].nb_sites == 8 && composantes[1].nb_sites == 1);
        VERIFIER(dfs_contient(composantes[0].sites, composantes[0].nb_sites, "C1"));
        VERIFIER(dfs_contient(composantes[0].sites, composantes[0].nb_sites, "C2"));
        VERIFIER(strcmp(composantes[1].sites[0].id, "Q4") == 0);
    }
    composantes_connexes_liberer(composantes, nombre);

    sites.nb_sites = 1000;
    sites.sites = allocation_requise(calloc(sites.nb_sites, sizeof *sites.sites));
    graphe.nb_fibres = 999;
    graphe.fibres = allocation_requise(calloc(graphe.nb_fibres, sizeof *graphe.fibres));
    for (size_t i = 0; i < sites.nb_sites; i++) {
        snprintf(sites.sites[i].id, sizeof sites.sites[i].id, "S%zu", i);
        if (i > 0)
            graphe.fibres[i - 1] = (Fibre){&sites.sites[i], &sites.sites[i - 1], 1, FIBRE_DISPONIBLE};
    }
    composantes = get_composantes_connexes(&graphe, &nombre);
    VERIFIER(composantes != NULL && nombre == 1);
    if (composantes != NULL && nombre == 1) {
        VERIFIER(composantes[0].nb_sites == 1000);
        VERIFIER(dfs_contient(composantes[0].sites, composantes[0].nb_sites, "S999"));
    }
    composantes_connexes_liberer(composantes, nombre);
    free(graphe.fibres);
    graphe.fibres = NULL;
    graphe.nb_fibres = 0;
    composantes = get_composantes_connexes(&graphe, &nombre);
    VERIFIER(composantes != NULL && nombre == 1000);
    if (composantes != NULL && nombre == 1000) {
        int tous_isoles = 1;
        for (size_t i = 0; i < nombre; i++) {
            if (composantes[i].nb_sites != 1 ||
                strcmp(composantes[i].sites[0].id, sites.sites[i].id) != 0)
                tous_isoles = 0;
        }
        VERIFIER(tous_isoles);
    }
    composantes_connexes_liberer(composantes, nombre);
    free(sites.sites);
}

static void test_itineraire_min_arcs(void) {
    printf("Itineraire BFS : minimum d'arcs, predecesseurs, cycles et fermetures\n");
    Site lieux[] = {
        {.id = "A"}, {.id = "B"}, {.id = "C"},
        {.id = "D"}, {.id = "E"}, {.id = "X"}
    };
    Site copie_d = lieux[3];
    TableauSites sites = {lieux, 6};
    Route liaisons[] = {
        {&lieux[0], &lieux[1], 1, 1, ROUTE_OUVERTE},
        {&lieux[1], &lieux[2], 1, 1, ROUTE_OUVERTE},
        {&lieux[2], &lieux[3], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], NULL, 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &lieux[4], 100, 100, ROUTE_OUVERTE},
        {&lieux[4], &lieux[3], 100, 100, ROUTE_TRAVAUX},
        {&lieux[1], &lieux[3], 1, 1, ROUTE_FERMEE},
        {&lieux[0], &lieux[3], 0, 0, ROUTE_FERMEE},
        {&lieux[2], &lieux[0], 1, 1, ROUTE_OUVERTE},
        {&lieux[1], &lieux[1], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &lieux[4], 100, 100, ROUTE_OUVERTE},
        {NULL, &lieux[0], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &copie_d, 0, 0, ROUTE_OUVERTE}
    };
    GrapheRoutier graphe = {&sites, liaisons, sizeof liaisons / sizeof liaisons[0]};
    Site sites_avant[6];
    Route routes_avant[sizeof liaisons / sizeof liaisons[0]];
    memcpy(sites_avant, lieux, sizeof lieux);
    memcpy(routes_avant, liaisons, sizeof liaisons);
    size_t nombre = 99;
    Site *itineraire = get_itineraire_min_arcs("A", "D", &graphe, &nombre);
    /* A-E-D : deux arcs lents, plutot que les trois arcs rapides A-B-C-D. */
    VERIFIER(itineraire != NULL && nombre == 3);
    if (itineraire != NULL && nombre == 3) {
        VERIFIER(strcmp(itineraire[0].id, "A") == 0);
        VERIFIER(strcmp(itineraire[1].id, "E") == 0);
        VERIFIER(strcmp(itineraire[2].id, "D") == 0);
        itineraire[0].longitude = 42;
    }
    free(itineraire);
    VERIFIER(memcmp(sites_avant, lieux, sizeof lieux) == 0);
    VERIFIER(memcmp(routes_avant, liaisons, sizeof liaisons) == 0);
    itineraire = get_itineraire_min_arcs("D", "A", &graphe, &nombre);
    VERIFIER(itineraire == NULL && nombre == 0);
    free(itineraire);
    itineraire = get_itineraire_min_arcs("A", "X", &graphe, &nombre);
    VERIFIER(itineraire == NULL && nombre == 0);
    free(itineraire);
    itineraire = get_itineraire_min_arcs("X", "X", &graphe, &nombre);
    VERIFIER(itineraire != NULL && nombre == 1);
    if (itineraire != NULL && nombre == 1)
        VERIFIER(strcmp(itineraire[0].id, "X") == 0);
    free(itineraire);

    /* A-B-D et A-E-D ont deux arcs : B est decouvert avant E. */
    liaisons[6].statut = ROUTE_OUVERTE;
    itineraire = get_itineraire_min_arcs("A", "D", &graphe, &nombre);
    VERIFIER(itineraire != NULL && nombre == 3);
    if (itineraire != NULL && nombre == 3)
        VERIFIER(strcmp(itineraire[1].id, "B") == 0);
    free(itineraire);
    liaisons[7].statut = ROUTE_TRAVAUX;
    itineraire = get_itineraire_min_arcs("A", "D", &graphe, &nombre);
    VERIFIER(itineraire != NULL && nombre == 2);
    if (itineraire != NULL && nombre == 2)
        VERIFIER(strcmp(itineraire[0].id, "A") == 0 && strcmp(itineraire[1].id, "D") == 0);
    free(itineraire);
}

static void test_itineraire_arguments(void) {
    printf("Itineraire BFS : arguments invalides et graphe sans routes\n");
    Site lieux[] = {{.id = "A"}, {.id = "B"}};
    TableauSites sites = {lieux, 2};
    GrapheRoutier graphe = {&sites, NULL, 0};
    size_t nombre = 99;
    Site *itineraire = get_itineraire_min_arcs("A", "A", &graphe, &nombre);
    VERIFIER(itineraire != NULL && nombre == 1);
    free(itineraire);
    itineraire = get_itineraire_min_arcs("A", "B", &graphe, &nombre);
    VERIFIER(itineraire == NULL && nombre == 0);
    free(itineraire);
    const char *identifiants_invalides[] = {NULL, "", "absent"};
    for (size_t i = 0; i < 3; i++) {
        nombre = 99;
        itineraire = get_itineraire_min_arcs(identifiants_invalides[i], "A", &graphe, &nombre);
        VERIFIER(itineraire == NULL && nombre == 0);
        free(itineraire);
        nombre = 99;
        itineraire = get_itineraire_min_arcs("A", identifiants_invalides[i], &graphe, &nombre);
        VERIFIER(itineraire == NULL && nombre == 0);
        free(itineraire);
    }
    VERIFIER(get_itineraire_min_arcs("A", "A", &graphe, NULL) == NULL);
    TableauSites vide = {0};
    TableauSites sans_tableau = {NULL, 1};
    TableauSites trop_grand = {lieux, SIZE_MAX};
    Route route = {&lieux[0], &lieux[1], 1, 1, ROUTE_OUVERTE};
    GrapheRoutier invalides[] = {
        {NULL, NULL, 0}, {&vide, NULL, 0}, {&sans_tableau, NULL, 0},
        {&trop_grand, NULL, 0}, {&sites, NULL, 1}, {&sites, &route, SIZE_MAX}
    };
    for (size_t i = 0; i < sizeof invalides / sizeof invalides[0]; i++) {
        nombre = 99;
        itineraire = get_itineraire_min_arcs("A", "B", &invalides[i], &nombre);
        VERIFIER(itineraire == NULL && nombre == 0);
        free(itineraire);
    }
    nombre = 99;
    itineraire = get_itineraire_min_arcs("A", "B", NULL, &nombre);
    VERIFIER(itineraire == NULL && nombre == 0);
    free(itineraire);
}

static void test_cycles_orientes(void) {
    printf("Cycles orientes : convergence, parties deconnectees, boucles et statuts\n");
    Site lieux[] = {
        {.id = "A"}, {.id = "B"}, {.id = "C"}, {.id = "D"},
        {.id = "E"}, {.id = "F"}, {.id = "X"}
    };
    Site copie_a = lieux[0];
    TableauSites sites = {lieux, 7};
    Route liaisons[] = {
        {&lieux[0], &lieux[1], 1, 1, ROUTE_OUVERTE},
        {&lieux[1], &lieux[3], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &lieux[2], 1, 1, ROUTE_OUVERTE},
        {&lieux[2], &lieux[3], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &lieux[3], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &lieux[1], 1, 1, ROUTE_OUVERTE},
        {&lieux[4], &lieux[5], 1, 1, ROUTE_OUVERTE},
        {&lieux[5], &lieux[4], 1, 1, ROUTE_FERMEE},
        {&lieux[3], &lieux[0], 1, 1, ROUTE_FERMEE},
        {&lieux[6], &lieux[6], 1, 1, ROUTE_FERMEE},
        {&lieux[1], &lieux[0], 1, 1, ROUTE_FERMEE},
        {&lieux[0], NULL, 1, 1, ROUTE_OUVERTE},
        {NULL, &lieux[0], 1, 1, ROUTE_OUVERTE},
        {&lieux[0], &copie_a, 1, 1, ROUTE_OUVERTE},
        {&copie_a, &lieux[0], 1, 1, ROUTE_OUVERTE}
    };
    GrapheRoutier graphe = {&sites, liaisons, sizeof liaisons / sizeof liaisons[0]};
    Site sites_avant[7];
    Route routes_avant[sizeof liaisons / sizeof liaisons[0]];
    memcpy(sites_avant, lieux, sizeof lieux);
    memcpy(routes_avant, liaisons, sizeof liaisons);
    /* A-B-D et A-C-D se rejoignent sans cycle ; les arcs doubles non plus. */
    VERIFIER(detecter_cycle_oriente(&graphe) == 0);
    VERIFIER(memcmp(sites_avant, lieux, sizeof lieux) == 0);
    VERIFIER(memcmp(routes_avant, liaisons, sizeof liaisons) == 0);

    liaisons[7].statut = ROUTE_OUVERTE;
    VERIFIER(detecter_cycle_oriente(&graphe) == 1); /* E-F-E, hors du depart A. */
    liaisons[7].statut = ROUTE_TRAVAUX;
    VERIFIER(detecter_cycle_oriente(&graphe) == 1);
    liaisons[7].statut = ROUTE_FERMEE;
    VERIFIER(detecter_cycle_oriente(&graphe) == 0);
    liaisons[8].statut = ROUTE_OUVERTE;
    VERIFIER(detecter_cycle_oriente(&graphe) == 1); /* A-B-D-A. */
    VERIFIER(liaisons[8].statut == ROUTE_OUVERTE && lieux[0].longitude == 0);
    liaisons[8].statut = ROUTE_FERMEE;
    liaisons[9].statut = ROUTE_OUVERTE;
    VERIFIER(detecter_cycle_oriente(&graphe) == 1); /* X-X. */
    liaisons[9].statut = ROUTE_FERMEE;
    liaisons[10].statut = ROUTE_OUVERTE;
    VERIFIER(detecter_cycle_oriente(&graphe) == 1); /* A-B-A. */
    liaisons[10].statut = ROUTE_FERMEE;
    VERIFIER(detecter_cycle_oriente(&graphe) == 0);
    VERIFIER(memcmp(sites_avant, lieux, sizeof lieux) == 0);
    VERIFIER(memcmp(routes_avant, liaisons, sizeof liaisons) == 0);
}

static void test_cycles_orientes_arguments(void) {
    printf("Cycles orientes : graphes vides, sites isoles et arguments invalides\n");
    TableauSites vide = {0};
    GrapheRoutier graphe = {&vide, NULL, 0};
    VERIFIER(detecter_cycle_oriente(&graphe) == 0);
    Site site = {.id = "A"};
    TableauSites sites = {&site, 1};
    graphe.sites = &sites;
    VERIFIER(detecter_cycle_oriente(&graphe) == 0);
    Route boucle = {&site, &site, 1, 1, ROUTE_OUVERTE};
    graphe.routes = &boucle;
    graphe.nb_routes = 1;
    VERIFIER(detecter_cycle_oriente(&graphe) == 1);

    VERIFIER(detecter_cycle_oriente(NULL) == -1);
    TableauSites sans_tableau = {NULL, 1};
    TableauSites trop_grand = {&site, SIZE_MAX};
    GrapheRoutier invalides[] = {
        {NULL, NULL, 0}, {&sans_tableau, NULL, 0}, {&trop_grand, NULL, 0},
        {&sites, NULL, 1}, {&sites, &boucle, SIZE_MAX}
    };
    for (size_t i = 0; i < sizeof invalides / sizeof invalides[0]; i++)
        VERIFIER(detecter_cycle_oriente(&invalides[i]) == -1);
}

static void test_diagnostic_sites(void) {
    printf("Diagnostic : sites isoles, non atteignables et casernes multiples\n");
    Site lieux[] = {
        {.id = "C1", .type = "caserne"}, {.id = "C2", .type = "caserne"},
        {.id = "A"}, {.id = "B"}, {.id = "X"}, {.id = "I"}, {.id = "L"}
    };
    Site copie = lieux[5];
    TableauSites sites = {lieux, 7};
    Route routes[] = {
        {&lieux[0], &lieux[2], 1, 1, ROUTE_OUVERTE},
        {&lieux[2], &lieux[3], 1, 1, ROUTE_TRAVAUX},
        {&lieux[4], &lieux[3], 1, 1, ROUTE_OUVERTE},
        {&lieux[1], &lieux[6], 1, 1, ROUTE_FERMEE},
        {&lieux[6], &lieux[6], 1, 1, ROUTE_OUVERTE},
        {&lieux[5], NULL, 1, 1, ROUTE_OUVERTE},
        {&lieux[5], &copie, 1, 1, ROUTE_OUVERTE}
    };
    Fibre fibres[] = {
        {&lieux[0], &lieux[2], 1, FIBRE_DISPONIBLE},
        {&lieux[2], &lieux[3], 1, FIBRE_DISPONIBLE},
        {&lieux[1], &lieux[4], 1, FIBRE_INTERDITE},
        {&lieux[4], &lieux[5], 1, FIBRE_EN_PANNE},
        {&lieux[5], &lieux[1], 1, FIBRE_EN_TRAVAUX},
        {&lieux[6], &lieux[6], 1, FIBRE_DISPONIBLE},
        {&lieux[5], &copie, 1, FIBRE_DISPONIBLE},
        {NULL, &lieux[5], 1, FIBRE_DISPONIBLE}
    };
    GrapheRoutier routier = {&sites, routes, sizeof routes / sizeof routes[0]};
    GrapheFibre fibre = {&sites, fibres, sizeof fibres / sizeof fibres[0]};
    size_t nombre = 99;
    Site *resultat = get_sites_isoles_routier(&routier, &nombre);
    VERIFIER(resultat != NULL && nombre == 2);
    if (resultat != NULL && nombre == 2) {
        VERIFIER(strcmp(resultat[0].id, "C2") == 0);
        VERIFIER(strcmp(resultat[1].id, "I") == 0);
        VERIFIER(!dfs_contient(resultat, nombre, "B")); /* Un puits n'est pas isole. */
        VERIFIER(!dfs_contient(resultat, nombre, "X")); /* Une source non plus. */
        VERIFIER(!dfs_contient(resultat, nombre, "L")); /* La boucle compte. */
        resultat[0].longitude = 42;
        VERIFIER(lieux[1].longitude == 0);
    }
    free(resultat);
    resultat = get_sites_isoles_fibre(&fibre, &nombre);
    VERIFIER(resultat != NULL && nombre == 3);
    if (resultat != NULL && nombre == 3) {
        VERIFIER(strcmp(resultat[0].id, "C2") == 0);
        VERIFIER(strcmp(resultat[1].id, "X") == 0);
        VERIFIER(strcmp(resultat[2].id, "I") == 0);
    }
    free(resultat);
    Site casernes[] = {lieux[0], lieux[1]};
    const char *methodes[] = {"BFS", "DFS"};
    for (size_t m = 0; m < 2; m++) {
        resultat = get_sites_non_accessibles(casernes, 2, methodes[m], &routier, &nombre);
        VERIFIER(resultat != NULL && nombre == 3);
        if (resultat != NULL && nombre == 3) {
            VERIFIER(strcmp(resultat[0].id, "X") == 0);
            VERIFIER(strcmp(resultat[1].id, "I") == 0);
            VERIFIER(strcmp(resultat[2].id, "L") == 0);
        }
        free(resultat);
        resultat = get_sites_non_accessibles(casernes, 1, methodes[m], &routier, &nombre);
        VERIFIER(resultat != NULL && nombre == 4);
        if (resultat != NULL)
            VERIFIER(dfs_contient(resultat, nombre, "C2"));
        free(resultat);
        resultat = get_sites_non_accessibles(NULL, 0, methodes[m], &routier, &nombre);
        VERIFIER(resultat != NULL && nombre == sites.nb_sites);
        free(resultat);
    }
    routes[3].statut = ROUTE_TRAVAUX;
    resultat = get_sites_non_accessibles(casernes, 2, "BFS", &routier, &nombre);
    VERIFIER(resultat != NULL && nombre == 2);
    if (resultat != NULL) {
        VERIFIER(dfs_contient(resultat, nombre, "X"));
        VERIFIER(dfs_contient(resultat, nombre, "I"));
    }
    free(resultat);
    VERIFIER(routes[3].statut == ROUTE_TRAVAUX);
    VERIFIER(fibres[2].statut == FIBRE_INTERDITE);
    routier = (GrapheRoutier){&sites, NULL, 0};
    fibre = (GrapheFibre){&sites, NULL, 0};
    resultat = get_sites_isoles_routier(&routier, &nombre);
    VERIFIER(resultat != NULL && nombre == sites.nb_sites);
    free(resultat);
    resultat = get_sites_isoles_fibre(&fibre, &nombre);
    VERIFIER(resultat != NULL && nombre == sites.nb_sites);
    free(resultat);
}

static void test_diagnostic_arguments(void) {
    printf("Diagnostic : resultats vides et arguments invalides\n");
    TableauSites vide = {0};
    GrapheRoutier routier = {&vide, NULL, 0};
    GrapheFibre fibre = {&vide, NULL, 0};
    size_t nombre = 99;
    Site *resultat = get_sites_isoles_routier(&routier, &nombre);
    VERIFIER(resultat != NULL && nombre == 0);
    free(resultat);
    resultat = get_sites_isoles_fibre(&fibre, &nombre);
    VERIFIER(resultat != NULL && nombre == 0);
    free(resultat);
    resultat = get_sites_non_accessibles(NULL, 0, "BFS", &routier, &nombre);
    VERIFIER(resultat != NULL && nombre == 0);
    free(resultat);
    VERIFIER(get_sites_isoles_routier(&routier, NULL) == NULL);
    VERIFIER(get_sites_isoles_fibre(&fibre, NULL) == NULL);
    VERIFIER(get_sites_non_accessibles(NULL, 0, "BFS", &routier, NULL) == NULL);
    const char *methodes_invalides[] = {NULL, "", "bfs"};
    for (size_t i = 0; i < 3; i++) {
        nombre = 99;
        resultat = get_sites_non_accessibles(NULL, 0, methodes_invalides[i], &routier, &nombre);
        VERIFIER(resultat == NULL && nombre == 0);
        free(resultat);
    }
    Site site = {.id = "C1", .type = "caserne"};
    TableauSites sites = {&site, 1};
    TableauSites manquants = {NULL, 1};
    TableauSites trop_grand = {&site, SIZE_MAX};
    Route route = {&site, &site, 1, 1, ROUTE_OUVERTE};
    Fibre troncon = {&site, &site, 1, FIBRE_DISPONIBLE};
    GrapheRoutier routes_invalides[] = {
        {NULL, NULL, 0}, {&manquants, NULL, 0}, {&trop_grand, NULL, 0},
        {&sites, NULL, 1}, {&sites, &route, SIZE_MAX}
    };
    GrapheFibre fibres_invalides[] = {
        {NULL, NULL, 0}, {&manquants, NULL, 0}, {&trop_grand, NULL, 0},
        {&sites, NULL, 1}, {&sites, &troncon, SIZE_MAX}
    };
    for (size_t i = 0; i < 5; i++) {
        nombre = 99;
        resultat = get_sites_isoles_routier(&routes_invalides[i], &nombre);
        VERIFIER(resultat == NULL && nombre == 0);
        free(resultat);
        nombre = 99;
        resultat = get_sites_isoles_fibre(&fibres_invalides[i], &nombre);
        VERIFIER(resultat == NULL && nombre == 0);
        free(resultat);
        nombre = 99;
        resultat = get_sites_non_accessibles(NULL, 0, "BFS", &routes_invalides[i], &nombre);
        VERIFIER(resultat == NULL && nombre == 0);
        free(resultat);
    }
    nombre = 99;
    resultat = get_sites_isoles_routier(NULL, &nombre);
    VERIFIER(resultat == NULL && nombre == 0);
    free(resultat);
    nombre = 99;
    resultat = get_sites_isoles_fibre(NULL, &nombre);
    VERIFIER(resultat == NULL && nombre == 0);
    free(resultat);
    nombre = 99;
    resultat = get_sites_non_accessibles(NULL, 1, "BFS", &routier, &nombre);
    VERIFIER(resultat == NULL && nombre == 0);
    free(resultat);
    routier.sites = &sites;
    resultat = get_sites_non_accessibles(&site, 1, "BFS", &routier, &nombre);
    VERIFIER(resultat != NULL && nombre == 0);
    free(resultat);
}

int main(void) {
    test_sites();
    test_routes();
    test_fibres();
    test_partage_sites();
    test_cas_limites();
    test_tableau_sites_nombreux();
    test_chargement_sites_csv();
    test_chargement_sites_csv_invalide();
    test_retour_tableau_sites();
    test_chargement_liaisons_csv();
    test_liaisons_csv_invalides();
    test_dfs_regressions();
    test_bfs_regressions();
    test_accessibilite_casernes();
    test_parcours_donnees_et_chaine();
    test_composantes_fibre();
    test_composantes_fibre_arguments();
    test_composantes_fibre_csv_et_taille();
    test_itineraire_min_arcs();
    test_itineraire_arguments();
    test_cycles_orientes();
    test_cycles_orientes_arguments();
    test_diagnostic_sites();
    test_diagnostic_arguments();
    printf("\n%d verification(s), %d echec(s)\n", nb_tests, nb_echecs);
    return nb_echecs == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
