/*
 * chemins.h - Plus courts chemins (chapitre 3 du cours).
 * Étape 1 : Dijkstra (traduction de l'ancien Dijkstra.java).
 * Bellman-Ford et Floyd-Warshall seront ajoutés ici à l'étape 4.
 *
 * Convention du cours : d[v] = distance de la source à v (INFINI si inaccessible),
 *                       pred[v] = prédécesseur π[v] de v sur le chemin (-1 = ⊥).
 */
#ifndef CHEMINS_H
#define CHEMINS_H

#include "graphe.h" /* définit aussi INFINI */

/* Dijkstra avec tas binaire, O((n + m) log n). dist et pred : tableaux de taille g->n.
 * Renvoie 0, ou -1 si la source est invalide ou si un arc est de poids négatif
 * (Dijkstra n'est pas correct dans ce cas : utiliser Bellman-Ford). */
int dijkstra(const Graphe *g, int source, int dist[], int pred[]);

/* Reconstruit le chemin source -> destination en remontant pred[].
 * Écrit les indices des sommets dans chemin[] (taille g->n) et renvoie leur nombre,
 * ou 0 si la destination n'est pas accessible. */
int reconstruire_chemin(const Graphe *g, const int pred[], int source, int destination, int chemin[]);

#endif
