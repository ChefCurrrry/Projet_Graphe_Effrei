/*
 * graphe.h - Graphe orienté valué (traduction en C de Arc, IGraphe, IGrapheConst, Graphe,
 *            GrapheHHAdj, GrapheLAdj, GrapheMAdj et GrapheLArcs de l'ancien projet).
 *
 * Représentation : « liste des successeurs » du cours (CM1) = un tableau de n listes chaînées.
 *   - chaque sommet a un nom (ex. "C1") et un indice 0..n-1 ;
 *   - une table de hachage nom -> indice remplace la HashMap<String, ...> de GrapheHHAdj
 *     (recherche d'un sommet en O(1) en moyenne) ;
 *   - les algorithmes travaillent sur les indices (tableaux dist[], pred[] de taille n).
 *
 * Mêmes règles que l'interface IGraphe de l'ancien projet :
 *   - ajouter un sommet déjà présent ne fait rien ;
 *   - ajouter un arc crée ses sommets s'ils n'existent pas ; un arc déjà présent est refusé ;
 *   - ôter un arc absent est refusé.
 * Les valuations peuvent être négatives (Bellman-Ford, module 3).
 */
#ifndef GRAPHE_H
#define GRAPHE_H

#include <limits.h>

/* « Pas d'arc » dans la matrice d'adjacence, distance ∞ dans les algorithmes. */
#define INFINI INT_MAX

/* Arc u -> v (ancienne classe Arc), maillon de la liste des successeurs de u. */
typedef struct Arc {
    int source;          /* indice du sommet d'origine */
    int destination;     /* indice du sommet de destination */
    int valuation;       /* poids c(u, v), éventuellement négatif */
    struct Arc *suivant; /* arc suivant dans la liste des successeurs de source */
} Arc;

typedef struct {
    char *nom;  /* identifiant du sommet */
    Arc *succ;  /* liste chaînée des arcs sortants, dans l'ordre d'ajout */
    int degre;  /* degré extérieur d+(i) */
} Sommet;

typedef struct {
    Sommet *sommets;  /* sommets[0..n-1] */
    int n;            /* nombre de sommets |X| */
    int m;            /* nombre d'arcs |U| */
    int capacite;     /* taille allouée de sommets[] */
    int *table;       /* table de hachage : nom -> indice (-1 = case vide) */
    int taille_table;
} Graphe;

Graphe *graphe_creer(void);
void graphe_detruire(Graphe *g);

/* Renvoie l'indice du sommet (le crée s'il n'existe pas). */
int graphe_ajouter_sommet(Graphe *g, const char *nom);
/* Indice du sommet, -1 s'il n'existe pas. */
int graphe_indice(const Graphe *g, const char *nom);
const char *graphe_nom(const Graphe *g, int indice);

/* 0 si l'arc est ajouté, -1 s'il existait déjà (les sommets sont créés si besoin). */
int graphe_ajouter_arc(Graphe *g, const char *source, const char *destination, int valuation);
/* 0 si l'arc est retiré, -1 s'il n'existe pas. */
int graphe_oter_arc(Graphe *g, const char *source, const char *destination);
int graphe_contient_arc(const Graphe *g, const char *source, const char *destination);
/* L'arc u -> v (par indices), NULL s'il n'existe pas. */
Arc *graphe_arc(const Graphe *g, int u, int v);

/* Construit le graphe depuis une chaîne au format de l'ancien projet :
 * "A-B(5), A-C(10), B-C(3), E:"  (E: = sommet sans successeur).  0 si OK, -1 si erreur. */
int graphe_peupler(Graphe *g, const char *str);

/* Ancien toAString() : sommets et successeurs triés par nom. Chaîne à libérer avec free(). */
char *graphe_en_chaine(const Graphe *g);
void graphe_afficher(const Graphe *g);

/* ---- Autres représentations (anciennes classes GrapheMAdj et GrapheLArcs) ----
 * Ce ne sont plus des graphes à part entière : on les calcule à partir du graphe
 * principal quand un algorithme en a besoin. */

/* Ancien GrapheMAdj : matrice d'adjacence n x n rangée dans un seul tableau,
 * M[i * n + j] = valuation de l'arc i -> j, INFINI s'il n'y a pas d'arc.
 * (L'ancien code utilisait 0 pour « pas d'arc », ce qui le confondait avec un arc de poids 0.)
 * Mémoire O(n²) : sert à Floyd-Warshall. À libérer avec free(). */
int *graphe_matrice(const Graphe *g);

/* Ancien GrapheLArcs : tableau des m arcs (copies, champ suivant = NULL), pour
 * Bellman-Ford (« pour chaque arc (u,v) ∈ U ») et Kruskal (tri des arêtes).
 * À libérer avec free(). */
Arc *graphe_liste_arcs(const Graphe *g);

#endif
