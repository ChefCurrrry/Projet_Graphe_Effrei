/*
 * tests.c - Tests de l'étape 1, repris de l'ancien IGrapheTest.java et des exemples du cours.
 * Lancer : make test
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "chemins.h"
#include "graphe.h"

static int nb_tests = 0, nb_echecs = 0;

#define VERIFIER(condition)                                                     \
    do {                                                                        \
        nb_tests++;                                                             \
        if (!(condition)) {                                                     \
            nb_echecs++;                                                        \
            printf("  ÉCHEC ligne %d : %s\n", __LINE__, #condition);            \
        }                                                                       \
    } while (0)

/* Graphe de l'exercice 3.1 du poly de maths, avec un sommet isolé J (ancien IGrapheTest). */
static const char *G31 =
    "A-C(2), A-D(1), B-G(3), C-H(2), D-B(3), D-C(5), D-E(3), E-C(1), E-G(3), E-H(7), "
    "F:, G-B(2), G-F(1), H-F(4), H-G(2), I-H(10), J:";
static const char *G31A = /* mêmes arcs, non triés */
    "D-C(5), D-E(3), D-B(3), E-G(3), E-C(1), E-H(7), I-H(10), J:,"
    "G-B(2), G-F(1), F:, H-G(2), H-F(4), A-C(2), A-D(1), B-G(3), C-H(2) ";

static void test_exo3_1(void) {
    printf("Graphe de l'exercice 3.1 (ancien IGrapheTest)\n");
    Graphe *g = graphe_creer();
    VERIFIER(graphe_peupler(g, G31A) == 0);
    VERIFIER(g->n == 10);
    VERIFIER(g->m == 15);
    char *s = graphe_en_chaine(g);
    VERIFIER(strcmp(s, G31) == 0);
    free(s);

    VERIFIER(graphe_indice(g, "C") >= 0);
    VERIFIER(graphe_indice(g, "c") == -1);
    VERIFIER(graphe_contient_arc(g, "C", "H"));
    VERIFIER(!graphe_contient_arc(g, "H", "C")); /* orienté */
    VERIFIER(graphe_arc(g, graphe_indice(g, "E"), graphe_indice(g, "H"))->valuation == 7);
    VERIFIER(g->sommets[graphe_indice(g, "D")].degre == 3);

    graphe_ajouter_sommet(g, "A"); /* ne fait rien : déjà présent */
    VERIFIER(g->n == 10);
    VERIFIER(graphe_ajouter_arc(g, "G", "B", 1) == -1); /* déjà présent */
    VERIFIER(graphe_oter_arc(g, "X", "Y") == -1);       /* n'existe pas */

    VERIFIER(graphe_oter_arc(g, "C", "H") == 0);
    VERIFIER(!graphe_contient_arc(g, "C", "H"));
    VERIFIER(g->m == 14);
    graphe_detruire(g);
}

static void test_dijkstra_cours(void) {
    printf("Dijkstra, exemple du chapitre 3\n");
    Graphe *g = graphe_creer();
    graphe_peupler(g, "s-a(2), s-c(5), a-b(1), a-c(2), z:"); /* z : sommet isolé */
    int dist[5], pred[5], chemin[5];
    int s = graphe_indice(g, "s");
    VERIFIER(dijkstra(g, s, dist, pred) == 0);
    VERIFIER(dist[graphe_indice(g, "a")] == 2);
    VERIFIER(dist[graphe_indice(g, "b")] == 3);
    VERIFIER(dist[graphe_indice(g, "c")] == 4);
    VERIFIER(dist[graphe_indice(g, "z")] == INFINI);

    int k = reconstruire_chemin(g, pred, s, graphe_indice(g, "c"), chemin);
    VERIFIER(k == 3);
    printf("  chemin s -> c : ");
    for (int i = 0; i < k; i++)
        printf("%s%s", graphe_nom(g, chemin[i]), i + 1 < k ? " -> " : "");
    printf(" (distance %d)\n", dist[graphe_indice(g, "c")]);
    VERIFIER(reconstruire_chemin(g, pred, s, graphe_indice(g, "z"), chemin) == 0); /* inaccessible */
    graphe_detruire(g);
}

static void test_poids_negatifs(void) {
    printf("Poids négatifs\n");
    Graphe *g = graphe_creer();
    VERIFIER(graphe_peupler(g, "a-b(-2), b-c(3)") == 0); /* le graphe les accepte */
    VERIFIER(graphe_arc(g, 0, 1)->valuation == -2);
    int dist[3], pred[3];
    printf("  (message d'erreur attendu ci-dessous)\n");
    VERIFIER(dijkstra(g, 0, dist, pred) == -1); /* Dijkstra les refuse */
    graphe_detruire(g);
}

static void test_grand_graphe(void) {
    printf("Grand graphe (redimensionnement de la table de hachage)\n");
    Graphe *g = graphe_creer();
    char u[16], v[16];
    for (int i = 0; i < 2000; i++) {
        snprintf(u, sizeof u, "S%d", i);
        snprintf(v, sizeof v, "S%d", i + 1);
        graphe_ajouter_arc(g, u, v, 1);
    }
    VERIFIER(g->n == 2001);
    VERIFIER(g->m == 2000);
    int *dist = malloc(sizeof(int) * (size_t)g->n), *pred = malloc(sizeof(int) * (size_t)g->n);
    dijkstra(g, graphe_indice(g, "S0"), dist, pred);
    VERIFIER(dist[graphe_indice(g, "S2000")] == 2000);
    free(dist);
    free(pred);
    graphe_detruire(g);
}

/* Ancien GrapheTestMip : les représentations (listes, matrice, liste d'arcs) doivent décrire le même graphe. */
static void test_representations(void) {
    printf("Matrice d'adjacence et liste d'arcs (ancien GrapheTestMip)\n");
    Graphe *g = graphe_creer();
    graphe_peupler(g, G31A);
    graphe_ajouter_arc(g, "Z", "X", 0); /* arc de poids 0 : l'ancien GrapheMAdj le perdait */
    int n = g->n;

    int *M = graphe_matrice(g);
    int coherent = 1;
    for (int u = 0; u < n; u++)
        for (int v = 0; v < n; v++) {
            const Arc *a = graphe_arc(g, u, v);
            if ((a == NULL && M[u * n + v] != INFINI) || (a != NULL && M[u * n + v] != a->valuation))
                coherent = 0;
        }
    VERIFIER(coherent);
    VERIFIER(M[graphe_indice(g, "A") * n + graphe_indice(g, "D")] == 1);
    VERIFIER(M[graphe_indice(g, "Z") * n + graphe_indice(g, "X")] == 0);
    VERIFIER(M[graphe_indice(g, "X") * n + graphe_indice(g, "Z")] == INFINI);
    free(M);

    Arc *arcs = graphe_liste_arcs(g);
    int tous_presents = 1;
    for (int k = 0; k < g->m; k++) {
        const Arc *a = graphe_arc(g, arcs[k].source, arcs[k].destination);
        if (a == NULL || a->valuation != arcs[k].valuation)
            tous_presents = 0;
    }
    VERIFIER(tous_presents);
    VERIFIER(g->m == 16);
    free(arcs);
    graphe_detruire(g);
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0); /* affichage dans l'ordre avec les messages d'erreur */
    test_exo3_1();
    test_dijkstra_cours();
    test_poids_negatifs();
    test_grand_graphe();
    test_representations();
    printf("\n%d test(s), %d échec(s)\n", nb_tests, nb_echecs);
    return nb_echecs == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
