/*
 * chemins.c - Plus courts chemins (voir chemins.h).
 */
#include "chemins.h"

#include <stdio.h>
#include <stdlib.h>

/* ---------- tas binaire (remplace la PriorityQueue<Node> de Java) ---------- */

typedef struct {
    int sommet;
    int distance;
} Element; /* ancienne classe Node */

typedef struct {
    Element *t;
    int taille, capacite;
} Tas;

static void tas_ajouter(Tas *h, int sommet, int distance) {
    if (h->taille == h->capacite) {
        h->capacite = h->capacite * 2 + 1;
        Element *t = realloc(h->t, sizeof(Element) * (size_t)h->capacite);
        if (t == NULL) {
            fprintf(stderr, "Erreur : mémoire insuffisante\n");
            exit(EXIT_FAILURE);
        }
        h->t = t;
    }
    int i = h->taille++;
    h->t[i].sommet = sommet;
    h->t[i].distance = distance;
    while (i > 0 && h->t[(i - 1) / 2].distance > h->t[i].distance) { /* remontée */
        Element tmp = h->t[i];
        h->t[i] = h->t[(i - 1) / 2];
        h->t[(i - 1) / 2] = tmp;
        i = (i - 1) / 2;
    }
}

static Element tas_extraire_min(Tas *h) {
    Element min = h->t[0];
    h->t[0] = h->t[--h->taille];
    int i = 0;
    for (;;) { /* descente */
        int g = 2 * i + 1, d = 2 * i + 2, plus_petit = i;
        if (g < h->taille && h->t[g].distance < h->t[plus_petit].distance)
            plus_petit = g;
        if (d < h->taille && h->t[d].distance < h->t[plus_petit].distance)
            plus_petit = d;
        if (plus_petit == i)
            break;
        Element tmp = h->t[i];
        h->t[i] = h->t[plus_petit];
        h->t[plus_petit] = tmp;
        i = plus_petit;
    }
    return min;
}

/* ---------- Dijkstra ---------- */

int dijkstra(const Graphe *g, int source, int dist[], int pred[]) {
    if (source < 0 || source >= g->n) {
        fprintf(stderr, "Dijkstra : sommet source invalide\n");
        return -1;
    }
    for (int u = 0; u < g->n; u++)
        for (const Arc *a = g->sommets[u].succ; a != NULL; a = a->suivant)
            if (a->valuation < 0) {
                fprintf(stderr, "Dijkstra : arc de poids négatif %s-%s, utiliser Bellman-Ford\n",
                        g->sommets[u].nom, g->sommets[a->destination].nom);
                return -1;
            }

    /* Initialisation : d[s] = 0, d[v] = ∞, π[v] = ⊥, S = ∅ */
    char *fixe = calloc((size_t)g->n, 1); /* S : sommets définitivement traités */
    Tas tas = {NULL, 0, 0};
    for (int v = 0; v < g->n; v++) {
        dist[v] = INFINI;
        pred[v] = -1;
    }
    dist[source] = 0;
    tas_ajouter(&tas, source, 0);

    /* Boucle principale : u = sommet hors de S de distance minimale */
    while (tas.taille > 0) {
        int u = tas_extraire_min(&tas).sommet;
        if (fixe[u])
            continue; /* entrée périmée : u a déjà été fixé avec une distance plus petite */
        fixe[u] = 1;

        /* Relâchement des arcs sortants : d[v] <- min(d[v], d[u] + c(u,v)) */
        for (const Arc *a = g->sommets[u].succ; a != NULL; a = a->suivant) {
            int v = a->destination;
            if (!fixe[v] && dist[u] + a->valuation < dist[v]) {
                dist[v] = dist[u] + a->valuation;
                pred[v] = u;
                tas_ajouter(&tas, v, dist[v]);
            }
        }
    }
    free(tas.t);
    free(fixe);
    return 0;
}

/* ---------- reconstruction du chemin ---------- */

int reconstruire_chemin(const Graphe *g, const int pred[], int source, int destination, int chemin[]) {
    int k = 0;
    int courant = destination;
    while (courant != -1 && courant != source) {
        if (k >= g->n)
            return 0; /* sécurité : pred[] incohérent */
        chemin[k++] = courant;
        courant = pred[courant];
    }
    if (courant == -1)
        return 0; /* on n'est pas remonté jusqu'à la source : inaccessible */
    chemin[k++] = source;
    for (int i = 0, j = k - 1; i < j; i++, j--) { /* remis dans l'ordre source -> destination */
        int tmp = chemin[i];
        chemin[i] = chemin[j];
        chemin[j] = tmp;
    }
    return k;
}
