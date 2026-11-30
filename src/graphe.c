/*
 * graphe.c - Graphe orienté valué par listes de successeurs (voir graphe.h).
 */
#include "graphe.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- allocation ---------- */

static void *allouer(size_t taille) {
    void *p = malloc(taille);
    if (p == NULL) {
        fprintf(stderr, "Erreur : mémoire insuffisante\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

static char *dupliquer(const char *s) {
    size_t n = strlen(s) + 1;
    char *c = allouer(n);
    memcpy(c, s, n);
    return c;
}

/* ---------- table de hachage nom -> indice ---------- */

static unsigned long hacher(const char *s) { /* FNV-1a */
    unsigned long h = 2166136261UL;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= 16777619UL;
    }
    return h;
}

static void table_inserer(Graphe *g, int indice) {
    int i = (int)(hacher(g->sommets[indice].nom) % (unsigned long)g->taille_table);
    while (g->table[i] != -1)
        i = (i + 1) % g->taille_table; /* sondage linéaire */
    g->table[i] = indice;
}

static void table_initialiser(Graphe *g, int taille) {
    g->taille_table = taille;
    g->table = allouer(sizeof(int) * (size_t)taille);
    for (int i = 0; i < taille; i++)
        g->table[i] = -1;
}

static void table_agrandir(Graphe *g) {
    free(g->table);
    table_initialiser(g, g->taille_table * 2);
    for (int i = 0; i < g->n; i++)
        table_inserer(g, i);
}

/* ---------- création / destruction ---------- */

Graphe *graphe_creer(void) {
    Graphe *g = allouer(sizeof(Graphe));
    g->n = 0;
    g->m = 0;
    g->capacite = 16;
    g->sommets = allouer(sizeof(Sommet) * (size_t)g->capacite);
    table_initialiser(g, 32);
    return g;
}

void graphe_detruire(Graphe *g) {
    if (g == NULL)
        return;
    for (int i = 0; i < g->n; i++) {
        Arc *a = g->sommets[i].succ;
        while (a != NULL) {
            Arc *suivant = a->suivant;
            free(a);
            a = suivant;
        }
        free(g->sommets[i].nom);
    }
    free(g->sommets);
    free(g->table);
    free(g);
}

/* ---------- sommets ---------- */

int graphe_indice(const Graphe *g, const char *nom) {
    int i = (int)(hacher(nom) % (unsigned long)g->taille_table);
    while (g->table[i] != -1) {
        if (strcmp(g->sommets[g->table[i]].nom, nom) == 0)
            return g->table[i];
        i = (i + 1) % g->taille_table;
    }
    return -1;
}

const char *graphe_nom(const Graphe *g, int indice) {
    return g->sommets[indice].nom;
}

int graphe_ajouter_sommet(Graphe *g, const char *nom) {
    int i = graphe_indice(g, nom);
    if (i >= 0)
        return i; /* déjà présent : ne fait rien */
    if (g->n == g->capacite) {
        g->capacite *= 2;
        Sommet *t = realloc(g->sommets, sizeof(Sommet) * (size_t)g->capacite);
        if (t == NULL) {
            fprintf(stderr, "Erreur : mémoire insuffisante\n");
            exit(EXIT_FAILURE);
        }
        g->sommets = t;
    }
    if (2 * (g->n + 1) > g->taille_table)
        table_agrandir(g); /* garder la table remplie à moins de 50 % */
    g->sommets[g->n].nom = dupliquer(nom);
    g->sommets[g->n].succ = NULL;
    g->sommets[g->n].degre = 0;
    table_inserer(g, g->n);
    return g->n++;
}

/* ---------- arcs ---------- */

Arc *graphe_arc(const Graphe *g, int u, int v) {
    if (u < 0 || u >= g->n)
        return NULL;
    for (Arc *a = g->sommets[u].succ; a != NULL; a = a->suivant)
        if (a->destination == v)
            return a;
    return NULL;
}

int graphe_contient_arc(const Graphe *g, const char *source, const char *destination) {
    int u = graphe_indice(g, source), v = graphe_indice(g, destination);
    return u >= 0 && v >= 0 && graphe_arc(g, u, v) != NULL;
}

int graphe_ajouter_arc(Graphe *g, const char *source, const char *destination, int valuation) {
    int u = graphe_ajouter_sommet(g, source);
    int v = graphe_ajouter_sommet(g, destination);

    /* parcours de la liste : refuse un doublon et trouve la fin (ajout en queue = ordre du fichier) */
    Arc **fin = &g->sommets[u].succ;
    while (*fin != NULL) {
        if ((*fin)->destination == v)
            return -1;
        fin = &(*fin)->suivant;
    }
    Arc *a = allouer(sizeof(Arc));
    a->source = u;
    a->destination = v;
    a->valuation = valuation;
    a->suivant = NULL;
    *fin = a;
    g->sommets[u].degre++;
    g->m++;
    return 0;
}

int graphe_oter_arc(Graphe *g, const char *source, const char *destination) {
    int u = graphe_indice(g, source), v = graphe_indice(g, destination);
    if (u < 0 || v < 0)
        return -1;
    for (Arc **p = &g->sommets[u].succ; *p != NULL; p = &(*p)->suivant) {
        if ((*p)->destination == v) {
            Arc *a = *p;
            *p = a->suivant;
            free(a);
            g->sommets[u].degre--;
            g->m--;
            return 0;
        }
    }
    return -1;
}

/* ---------- peupler (ancien IGraphe.peupler) ---------- */

static char *nettoyer(char *s) { /* retire les espaces au début et à la fin */
    while (isspace((unsigned char)*s))
        s++;
    char *f = s + strlen(s);
    while (f > s && isspace((unsigned char)f[-1]))
        f--;
    *f = '\0';
    return s;
}

int graphe_peupler(Graphe *g, const char *str) {
    char *copie = dupliquer(str);
    int resultat = 0;
    for (char *morceau = strtok(copie, ","); morceau != NULL; morceau = strtok(NULL, ",")) {
        char *e = nettoyer(morceau);
        if (*e == '\0')
            continue;
        char *tiret = strchr(e, '-'); /* premier '-' seulement : "a-b(-2)" est accepté */
        if (tiret == NULL) {          /* "E:" : sommet sans successeur */
            char *deux_points = strchr(e, ':');
            if (deux_points != NULL)
                *deux_points = '\0';
            graphe_ajouter_sommet(g, nettoyer(e));
            continue;
        }
        *tiret = '\0';
        char *src = nettoyer(e);
        char *ouvrante = strchr(tiret + 1, '(');
        char *fermante = ouvrante ? strchr(ouvrante, ')') : NULL;
        if (ouvrante == NULL || fermante == NULL) {
            fprintf(stderr, "peupler : arc mal formé après '%s' (format attendu A-B(5))\n", src);
            resultat = -1;
            continue;
        }
        *ouvrante = '\0';
        char *dst = nettoyer(tiret + 1);
        char *fin_nombre;
        long val = strtol(ouvrante + 1, &fin_nombre, 10);
        if (fin_nombre != fermante) {
            fprintf(stderr, "peupler : valuation incorrecte pour %s-%s\n", src, dst);
            resultat = -1;
        } else if (graphe_ajouter_arc(g, src, dst, (int)val) != 0) {
            fprintf(stderr, "peupler : arc %s-%s déjà présent\n", src, dst);
            resultat = -1;
        }
    }
    free(copie);
    return resultat;
}

/* ---------- affichage (ancien toAString) ---------- */

/* qsort n'a pas de paramètre de contexte : le graphe à trier est passé par cette variable. */
static const Graphe *graphe_tri;

static int comparer_sommets(const void *a, const void *b) {
    return strcmp(graphe_tri->sommets[*(const int *)a].nom, graphe_tri->sommets[*(const int *)b].nom);
}

static int comparer_arcs(const void *a, const void *b) {
    const Arc *x = *(const Arc *const *)a, *y = *(const Arc *const *)b;
    return strcmp(graphe_tri->sommets[x->destination].nom, graphe_tri->sommets[y->destination].nom);
}

typedef struct {
    char *texte;
    size_t longueur, capacite;
} Tampon;

static void ajouter_texte(Tampon *t, const char *s) {
    size_t n = strlen(s);
    if (t->longueur + n + 1 > t->capacite) {
        while (t->longueur + n + 1 > t->capacite)
            t->capacite *= 2;
        char *nouveau = realloc(t->texte, t->capacite);
        if (nouveau == NULL) {
            fprintf(stderr, "Erreur : mémoire insuffisante\n");
            exit(EXIT_FAILURE);
        }
        t->texte = nouveau;
    }
    memcpy(t->texte + t->longueur, s, n + 1);
    t->longueur += n;
}

char *graphe_en_chaine(const Graphe *g) {
    Tampon t = {allouer(64), 0, 64};
    t.texte[0] = '\0';
    int *ordre = allouer(sizeof(int) * (size_t)(g->n > 0 ? g->n : 1));
    for (int i = 0; i < g->n; i++)
        ordre[i] = i;
    graphe_tri = g;
    qsort(ordre, (size_t)g->n, sizeof(int), comparer_sommets);

    char nombre[32];
    int premier = 1;
    for (int k = 0; k < g->n; k++) {
        const Sommet *s = &g->sommets[ordre[k]];
        if (!premier)
            ajouter_texte(&t, ", ");
        premier = 0;
        if (s->degre == 0) {
            ajouter_texte(&t, s->nom);
            ajouter_texte(&t, ":");
            continue;
        }
        const Arc **succ = allouer(sizeof(Arc *) * (size_t)s->degre);
        int d = 0;
        for (const Arc *a = s->succ; a != NULL; a = a->suivant)
            succ[d++] = a;
        qsort(succ, (size_t)d, sizeof(Arc *), comparer_arcs);
        for (int j = 0; j < d; j++) {
            if (j > 0)
                ajouter_texte(&t, ", ");
            ajouter_texte(&t, s->nom);
            ajouter_texte(&t, "-");
            ajouter_texte(&t, g->sommets[succ[j]->destination].nom);
            snprintf(nombre, sizeof nombre, "(%d)", succ[j]->valuation);
            ajouter_texte(&t, nombre);
        }
        free(succ);
    }
    free(ordre);
    return t.texte;
}

void graphe_afficher(const Graphe *g) {
    char *s = graphe_en_chaine(g);
    printf("%s\n", s);
    free(s);
}

/* ---------- ancien GrapheMAdj : matrice d'adjacence ---------- */

int *graphe_matrice(const Graphe *g) {
    size_t n = (size_t)g->n;
    int *M = allouer(sizeof(int) * (n * n > 0 ? n * n : 1));
    for (size_t k = 0; k < n * n; k++)
        M[k] = INFINI;
    for (int u = 0; u < g->n; u++)
        for (const Arc *a = g->sommets[u].succ; a != NULL; a = a->suivant)
            M[(size_t)u * n + (size_t)a->destination] = a->valuation;
    return M;
}

/* ---------- ancien GrapheLArcs : liste des arcs ---------- */

Arc *graphe_liste_arcs(const Graphe *g) {
    Arc *arcs = allouer(sizeof(Arc) * (size_t)(g->m > 0 ? g->m : 1));
    int k = 0;
    for (int u = 0; u < g->n; u++)
        for (const Arc *a = g->sommets[u].succ; a != NULL; a = a->suivant) {
            arcs[k] = *a;
            arcs[k].suivant = NULL;
            k++;
        }
    return arcs;
}
