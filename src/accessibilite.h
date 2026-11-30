//
// Created by thaim on 30/11/2026.
//

#ifndef PROJET_GRAPHE_EFFREI_ACCESSIBILITE_H
#define PROJET_GRAPHE_EFFREI_ACCESSIBILITE_H
#include "graphe.h"

typedef struct Accessibilite {
    Site *site_depart;

    Site *sites_accessibles;
    size_t nb_accessibles;

    Site *sites_non_accessibles;
    size_t nb_non_accessibles;
} Accessibilite;

/* DFS depuis un site existant, depart compris dans les accessibles.
 * Les routes fermees sont ignorees ; les travaux restent franchissables.
 * Une route avec une extremite NULL n'est pas parcourue.
 * NULL si depart absent, graphe invalide ou allocation impossible.
 * Les deux tableaux appartiennent au resultat ; site_depart est emprunte.
 * Liberer les tableaux puis le resultat avec free(), pas site_depart.
 * Le graphe original reste inchange. Ordre des non-accessibles non garanti. */
Accessibilite *get_accessiblite_DFS(const char *depart_id, GrapheRoutier *graphe);

/* Declaration reservee au futur BFS : implementation non fournie pour l'instant. */
Accessibilite *get_accessiblite_BFS(const char * depart_id, GrapheRoutier* graphe );

#endif //PROJET_GRAPHE_EFFREI_ACCESSIBILITE_H
