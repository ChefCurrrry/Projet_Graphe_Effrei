/*
 * accessibilite.c - Parcours routiers et composantes du reseau de fibre.
 * Les resultats contiennent des copies de Site ; les graphes restent inchanges.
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

Accessibilite *get_accessiblite_BFS(const char *depart_id, GrapheRoutier *graphe) {
    if (graphe == NULL || graphe->sites == NULL ||
        (graphe->nb_routes > 0 && graphe->routes == NULL))
        return NULL;

    const size_t size = graphe->sites->nb_sites;
    if (size == 0 || size > SIZE_MAX / sizeof(Site) ||
        size > SIZE_MAX / sizeof(Site *) || graphe->sites->sites == NULL)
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
    /* La file garde les adresses originales, utilisees par les routes. */
    const Site **file = malloc(size * sizeof *file);
    if (resultat->sites_accessibles == NULL ||
        resultat->sites_non_accessibles == NULL || file == NULL) {
        free(file);
        free(resultat->sites_accessibles);
        free(resultat->sites_non_accessibles);
        free(resultat);
        return NULL;
    }

    memcpy(resultat->sites_non_accessibles, graphe->sites->sites, size * sizeof(Site));
    resultat->sites_accessibles[0] = *depart;
    resultat->nb_accessibles = 1;
    resultat->nb_non_accessibles = size - 1;
    size_t position_depart = (size_t)(depart - graphe->sites->sites);
    resultat->sites_non_accessibles[position_depart] =
        resultat->sites_non_accessibles[resultat->nb_non_accessibles];

    size_t debut = 0;
    size_t fin = 0;
    file[fin++] = depart;
    while (debut < fin) {
        const Site *current_site = file[debut++];
        for (size_t i = 0; i < graphe->nb_routes; i++) {
            const Route *route = &graphe->routes[i];
            if (route->u != current_site || route->v == NULL ||
                route->statut == ROUTE_FERMEE)
                continue;

            const Site *v = route->v;
            size_t position = 0;
            while (position < resultat->nb_non_accessibles &&
                   strcmp(resultat->sites_non_accessibles[position].id, v->id) != 0)
                position++;
            /* Un site deja decouvert n'est plus dans les non-accessibles. */
            if (position == resultat->nb_non_accessibles)
                continue;

            resultat->sites_accessibles[resultat->nb_accessibles++] = *v;
            resultat->nb_non_accessibles--;
            resultat->sites_non_accessibles[position] =
                resultat->sites_non_accessibles[resultat->nb_non_accessibles];
            /* Marquer des la decouverte evite les doublons dans la file. */
            file[fin++] = v;
        }
    }

    free(file);
    return resultat;
}

static int liste_contient_site(const TableauSites *liste, const char *id) {
    for (size_t i = 0; i < liste->nb_sites; i++) {
        if (strcmp(liste->sites[i].id, id) == 0)
            return 1;
    }
    return 0;
}

Site *get_sites_accessibles(const Site *casernes, size_t nb_casernes,
                           const char *methode, GrapheRoutier *graphe,
                           size_t *nb_accessibles) {
    TableauSites resultat = {0};
    if (nb_accessibles == NULL)
        return NULL;
    *nb_accessibles = 0;
    if (methode == NULL)
        return NULL;

    Accessibilite *(*parcourir)(const char *, GrapheRoutier *);
    if (strcmp(methode, "BFS") == 0)
        parcourir = get_accessiblite_BFS;
    else if (strcmp(methode, "DFS") == 0)
        parcourir = get_accessiblite_DFS;
    else
        return NULL;

    if (graphe == NULL || graphe->sites == NULL ||
        (graphe->nb_routes > 0 && graphe->routes == NULL) ||
        (graphe->sites->nb_sites > 0 && graphe->sites->sites == NULL) ||
        (nb_casernes > 0 && casernes == NULL) ||
        graphe->nb_routes > SIZE_MAX / sizeof(Route) ||
        graphe->sites->nb_sites > SIZE_MAX / sizeof(Site) ||
        nb_casernes > SIZE_MAX / sizeof(Site))
        return NULL;

    /* Tout valider avant de lancer les parcours, meme en cas de doublons. */
    for (size_t i = 0; i < nb_casernes; i++) {
        const char *id = casernes[i].id;
        if (memchr(id, '\0', sizeof casernes[i].id) == NULL)
            return NULL;
        Site *caserne = sites_trouver(graphe->sites, id);
        if (caserne == NULL || strcmp(caserne->type, "caserne") != 0)
            return NULL;
    }

    size_t capacite = graphe->sites->nb_sites;
    resultat.sites = malloc((capacite > 0 ? capacite : 1) * sizeof(Site));
    if (resultat.sites == NULL)
        return NULL;

    for (size_t i = 0; i < nb_casernes; i++) {
        const char *id = casernes[i].id;
        /* Si cette caserne est deja atteinte, ses successeurs le sont aussi. */
        if (liste_contient_site(&resultat, id))
            continue;

        Accessibilite *parcours = parcourir(id, graphe);
        if (parcours == NULL) {
            free(resultat.sites);
            return NULL;
        }
        for (size_t j = 0; j < parcours->nb_accessibles; j++) {
            const Site *site = &parcours->sites_accessibles[j];
            if (!liste_contient_site(&resultat, site->id))
                resultat.sites[resultat.nb_sites++] = *site;
        }
        free(parcours->sites_accessibles);
        free(parcours->sites_non_accessibles);
        free(parcours);
    }
    *nb_accessibles = resultat.nb_sites;
    return resultat.sites;
}

void composantes_connexes_liberer(TableauSites *composantes, size_t nb_composantes) {
    if (composantes == NULL)
        return;
    for (size_t i = 0; i < nb_composantes; i++)
        free(composantes[i].sites);
    free(composantes);
}

/* Les extremites doivent pointer vers les sites partages du graphe. */
static size_t site_indice(const TableauSites *sites, const Site *site) {
    for (size_t i = 0; i < sites->nb_sites; i++) {
        if (&sites->sites[i] == site)
            return i;
    }
    return sites->nb_sites;
}

TableauSites *get_composantes_connexes(const GrapheFibre *graphe, size_t *nb_composantes) {
    if (nb_composantes == NULL)
        return NULL;
    *nb_composantes = 0;
    if (graphe == NULL || graphe->sites == NULL ||
        (graphe->nb_fibres > 0 && graphe->fibres == NULL) ||
        (graphe->sites->nb_sites > 0 && graphe->sites->sites == NULL) ||
        graphe->nb_fibres > SIZE_MAX / sizeof(Fibre))
        return NULL;

    const size_t nombre = graphe->sites->nb_sites;
    if (nombre > SIZE_MAX / sizeof(TableauSites) ||
        nombre > SIZE_MAX / sizeof(Site) || nombre > SIZE_MAX / sizeof(size_t))
        return NULL;

    /* Verifier les adresses sans dereferencer une extremite etrangere. */
    for (size_t i = 0; i < graphe->nb_fibres; i++) {
        if (site_indice(graphe->sites, graphe->fibres[i].u) == nombre ||
            site_indice(graphe->sites, graphe->fibres[i].v) == nombre)
            return NULL;
    }

    TableauSites *composantes = calloc(nombre > 0 ? nombre : 1, sizeof *composantes);
    if (composantes == NULL || nombre == 0)
        return composantes;

    unsigned char *visites = calloc(nombre, sizeof *visites);
    size_t *file = malloc(nombre * sizeof *file);
    size_t nombre_composantes = 0;
    if (visites == NULL || file == NULL)
        goto erreur;

    for (size_t depart = 0; depart < nombre; depart++) {
        if (visites[depart])
            continue;

        /* Un nouveau BFS explore exactement une composante. */
        size_t debut = 0;
        size_t fin = 0;
        visites[depart] = 1;
        file[fin++] = depart;
        while (debut < fin) {
            const Site *courant = &graphe->sites->sites[file[debut++]];
            for (size_t i = 0; i < graphe->nb_fibres; i++) {
                const Fibre *fibre = &graphe->fibres[i];
                if (fibre->statut != FIBRE_DISPONIBLE)
                    continue;

                const Site *voisin;
                if (fibre->u == courant)
                    voisin = fibre->v;
                else if (fibre->v == courant)
                    voisin = fibre->u;
                else
                    continue;

                size_t indice = site_indice(graphe->sites, voisin);
                if (indice == nombre || visites[indice])
                    continue;
                visites[indice] = 1;
                file[fin++] = indice;
            }
        }

        /* Allouer seulement la taille de cette composante, pas celle du graphe. */
        TableauSites *composante = &composantes[nombre_composantes];
        composante->sites = malloc(fin * sizeof *composante->sites);
        if (composante->sites == NULL)
            goto erreur;
        composante->nb_sites = fin;
        for (size_t i = 0; i < fin; i++)
            composante->sites[i] = graphe->sites->sites[file[i]];
        nombre_composantes++;
    }

    free(file);
    free(visites);
    *nb_composantes = nombre_composantes;
    return composantes;

erreur:
    free(file);
    free(visites);
    composantes_connexes_liberer(composantes, nombre_composantes);
    return NULL;
}

Site *get_itineraire_min_arcs(const char *depart_id, const char *destination_id,
                            const GrapheRoutier *graphe, size_t *nb_sites) {
    if (nb_sites == NULL)
        return NULL;
    *nb_sites = 0;
    if (graphe == NULL || graphe->sites == NULL ||
        (graphe->nb_routes > 0 && graphe->routes == NULL) ||
        graphe->nb_routes > SIZE_MAX / sizeof(Route))
        return NULL;

    const size_t nombre = graphe->sites->nb_sites;
    if (nombre == 0 || graphe->sites->sites == NULL ||
        nombre > SIZE_MAX / sizeof(Site) || nombre > SIZE_MAX / sizeof(size_t))
        return NULL;

    const Site *depart = sites_trouver(graphe->sites, depart_id);
    const Site *destination = sites_trouver(graphe->sites, destination_id);
    if (depart == NULL || destination == NULL)
        return NULL;
    const size_t indice_depart = (size_t)(depart - graphe->sites->sites);
    const size_t indice_destination = (size_t)(destination - graphe->sites->sites);

    Site *itineraire = NULL;
    size_t *pred = malloc(nombre * sizeof *pred);
    size_t *file = malloc(nombre * sizeof *file);
    if (pred == NULL || file == NULL)
        goto terminer;

    /* SIZE_MAX signifie non visite ; le depart est son propre predecesseur. */
    for (size_t i = 0; i < nombre; i++)
        pred[i] = SIZE_MAX;
    pred[indice_depart] = indice_depart;
    size_t debut = 0;
    size_t fin = 0;
    file[fin++] = indice_depart;

    while (debut < fin && pred[indice_destination] == SIZE_MAX) {
        size_t courant = file[debut++];
        for (size_t i = 0; i < graphe->nb_routes; i++) {
            const Route *route = &graphe->routes[i];
            if (route->u != &graphe->sites->sites[courant] || route->v == NULL ||
                route->statut == ROUTE_FERMEE)
                continue;

            size_t voisin = site_indice(graphe->sites, route->v);
            if (voisin == nombre || pred[voisin] != SIZE_MAX)
                continue;
            /* Marquer des la decouverte : un site n'entre qu'une fois en file. */
            pred[voisin] = courant;
            file[fin++] = voisin;
            if (voisin == indice_destination)
                break;
        }
    }
    if (pred[indice_destination] == SIZE_MAX)
        goto terminer;

    /* Remonter les predecesseurs pour compter les sites du chemin. */
    size_t longueur = 1;
    for (size_t i = indice_destination; i != indice_depart; i = pred[i])
        longueur++;
    itineraire = malloc(longueur * sizeof *itineraire);
    if (itineraire == NULL)
        goto terminer;

    /* Ecrire a rebours pour retourner directement depart -> destination. */
    size_t courant = indice_destination;
    for (size_t i = longueur; i > 0; i--) {
        itineraire[i - 1] = graphe->sites->sites[courant];
        courant = pred[courant];
    }
    *nb_sites = longueur;

terminer:
    free(file);
    free(pred);
    return itineraire;
}

enum { SOMMET_BLANC, SOMMET_GRIS, SOMMET_NOIR };

static int chercher_cycle_dfs(const GrapheRoutier *graphe, size_t courant,
                             unsigned char *couleurs) {
    couleurs[courant] = SOMMET_GRIS;
    for (size_t i = 0; i < graphe->nb_routes; i++) {
        const Route *route = &graphe->routes[i];
        if (route->u != &graphe->sites->sites[courant] || route->v == NULL ||
            route->statut == ROUTE_FERMEE)
            continue;

        size_t voisin = site_indice(graphe->sites, route->v);
        if (voisin == graphe->sites->nb_sites)
            continue;
        /* Revenir vers un sommet du chemin DFS en cours ferme un cycle. */
        if (couleurs[voisin] == SOMMET_GRIS)
            return 1;
        if (couleurs[voisin] == SOMMET_BLANC &&
            chercher_cycle_dfs(graphe, voisin, couleurs))
            return 1;
    }
    couleurs[courant] = SOMMET_NOIR;
    return 0;
}

int detecter_cycle_oriente(const GrapheRoutier *graphe) {
    if (graphe == NULL || graphe->sites == NULL ||
        (graphe->nb_routes > 0 && graphe->routes == NULL) ||
        (graphe->sites->nb_sites > 0 && graphe->sites->sites == NULL) ||
        graphe->nb_routes > SIZE_MAX / sizeof(Route) ||
        graphe->sites->nb_sites > SIZE_MAX / sizeof(Site))
        return -1;

    const size_t nombre = graphe->sites->nb_sites;
    if (nombre == 0)
        return 0;
    /* calloc initialise toutes les couleurs a SOMMET_BLANC (zero). */
    unsigned char *couleurs = calloc(nombre, sizeof *couleurs);
    if (couleurs == NULL)
        return -1;

    int cycle = 0;
    for (size_t i = 0; i < nombre; i++) {
        if (couleurs[i] == SOMMET_BLANC && chercher_cycle_dfs(graphe, i, couleurs)) {
            cycle = 1;
            break;
        }
    }
    free(couleurs);
    return cycle;
}

Site *get_sites_non_accessibles(const Site *casernes, size_t nb_casernes,
                               const char *methode, GrapheRoutier *graphe,
                               size_t *nb_non_accessibles) {
    if (nb_non_accessibles == NULL)
        return NULL;
    *nb_non_accessibles = 0;
    TableauSites accessibles = {0};
    accessibles.sites = get_sites_accessibles(casernes, nb_casernes, methode,
                                              graphe, &accessibles.nb_sites);
    if (accessibles.sites == NULL)
        return NULL;

    const size_t nombre = graphe->sites->nb_sites;
    Site *resultat = malloc((nombre > 0 ? nombre : 1) * sizeof *resultat);
    if (resultat == NULL) {
        free(accessibles.sites);
        return NULL;
    }
    for (size_t i = 0; i < nombre; i++) {
        const Site *site = &graphe->sites->sites[i];
        if (!liste_contient_site(&accessibles, site->id))
            resultat[(*nb_non_accessibles)++] = *site;
    }
    free(accessibles.sites);
    return resultat;
}

static Site *sites_non_marques(const TableauSites *sites, const unsigned char *marques,
                              size_t *nombre) {
    size_t capacite = sites->nb_sites;
    Site *resultat = malloc((capacite > 0 ? capacite : 1) * sizeof *resultat);
    if (resultat == NULL)
        return NULL;
    for (size_t i = 0; i < capacite; i++) {
        if (!marques[i])
            resultat[(*nombre)++] = sites->sites[i];
    }
    return resultat;
}

Site *get_sites_isoles_routier(const GrapheRoutier *graphe, size_t *nb_isoles) {
    if (nb_isoles == NULL)
        return NULL;
    *nb_isoles = 0;
    if (graphe == NULL || graphe->sites == NULL ||
        (graphe->nb_routes > 0 && graphe->routes == NULL) ||
        (graphe->sites->nb_sites > 0 && graphe->sites->sites == NULL) ||
        graphe->nb_routes > SIZE_MAX / sizeof(Route) ||
        graphe->sites->nb_sites > SIZE_MAX / sizeof(Site))
        return NULL;

    size_t nombre = graphe->sites->nb_sites;
    unsigned char *relies = calloc(nombre > 0 ? nombre : 1, sizeof *relies);
    if (relies == NULL)
        return NULL;
    for (size_t i = 0; i < graphe->nb_routes; i++) {
        const Route *route = &graphe->routes[i];
        if (route->statut == ROUTE_FERMEE)
            continue;
        size_t u = site_indice(graphe->sites, route->u);
        size_t v = site_indice(graphe->sites, route->v);
        if (u == nombre || v == nombre)
            continue;
        relies[u] = relies[v] = 1;
    }
    Site *resultat = sites_non_marques(graphe->sites, relies, nb_isoles);
    free(relies);
    return resultat;
}

Site *get_sites_isoles_fibre(const GrapheFibre *graphe, size_t *nb_isoles) {
    if (nb_isoles == NULL)
        return NULL;
    *nb_isoles = 0;
    if (graphe == NULL || graphe->sites == NULL ||
        (graphe->nb_fibres > 0 && graphe->fibres == NULL) ||
        (graphe->sites->nb_sites > 0 && graphe->sites->sites == NULL) ||
        graphe->nb_fibres > SIZE_MAX / sizeof(Fibre) ||
        graphe->sites->nb_sites > SIZE_MAX / sizeof(Site))
        return NULL;

    size_t nombre = graphe->sites->nb_sites;
    unsigned char *relies = calloc(nombre > 0 ? nombre : 1, sizeof *relies);
    if (relies == NULL)
        return NULL;
    for (size_t i = 0; i < graphe->nb_fibres; i++) {
        const Fibre *fibre = &graphe->fibres[i];
        if (fibre->statut != FIBRE_DISPONIBLE)
            continue;
        size_t u = site_indice(graphe->sites, fibre->u);
        size_t v = site_indice(graphe->sites, fibre->v);
        if (u == nombre || v == nombre)
            continue;
        relies[u] = relies[v] = 1;
    }
    Site *resultat = sites_non_marques(graphe->sites, relies, nb_isoles);
    free(relies);
    return resultat;
}
