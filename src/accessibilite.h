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

/* BFS avec les memes regles et la meme gestion memoire que le DFS.
 * Les accessibles sont classes par nombre croissant d'arcs depuis le depart.
 * A egalite, l'ordre depend du tableau des routes, sans tenir compte des temps. */
Accessibilite *get_accessiblite_BFS(const char *depart_id, GrapheRoutier *graphe);

/* Itineraire routier minimisant le nombre d'arcs, calcule par BFS.
 * Retourne les copies des sites dans l'ordre depart -> destination, tous deux
 * inclus. Le nombre d'arcs vaut *nb_sites - 1 si un itineraire est retourne.
 * Le sens des routes est respecte, les routes fermees sont ignorees et les
 * travaux restent franchissables. Les temps de trajet ne sont pas utilises.
 * Les routes avec une extremite NULL ou etrangere au graphe sont ignorees.
 * A egalite, le premier itineraire decouvert selon l'ordre des routes est choisi.
 * Depart = destination : un seul site, zero arc.
 * NULL si destination inaccessible, argument invalide ou allocation impossible.
 * nb_sites est obligatoire et remis a zero en cas d'echec.
 * Liberer le tableau retourne avec free(). Le graphe original reste inchange. */
Site *get_itineraire_min_arcs(const char *depart_id, const char *destination_id,
                            const GrapheRoutier *graphe, size_t *nb_sites);

/* Detection d'un cycle oriente par DFS recursif a trois couleurs.
 * Renvoie 1 si un cycle existe, 0 sinon (y compris pour un graphe vide),
 * -1 si le graphe est invalide ou si l'allocation echoue.
 * Tous les sites sont examines, meme dans des parties deconnectees.
 * Les routes fermees sont ignorees ; les travaux restent franchissables.
 * Les routes avec une extremite NULL ou etrangere au graphe sont ignorees.
 * Une boucle u -> u ou deux arcs u -> v et v -> u constituent un cycle.
 * Le graphe original reste inchange. Aucune allocation a liberer par l'appelant. */
int detecter_cycle_oriente(const GrapheRoutier *graphe);

/* Union des sites accessibles depuis les casernes, departs inclus, sans doublons.
 * Les casernes peuvent etre des copies : leurs identifiants servent a retrouver
 * les sites du graphe. Le graphe determine si chaque site est une caserne.
 * methode vaut exactement "BFS" ou "DFS". Les parcours existants sont reutilises.
 * Ordre : decouvertes du parcours de chaque caserne, dans l'ordre des casernes.
 * Ce n'est pas un classement des distances a la caserne la plus proche.
 * Une liste de casernes vide donne un tableau alloue de taille logique zero.
 * NULL si argument invalide, caserne absente/non-caserne ou echec d'allocation.
 * nb_accessibles est obligatoire et remis a zero en cas d'echec.
 * Liberer le tableau retourne avec free(). */
Site *get_sites_accessibles(const Site *casernes, size_t nb_casernes,
                           const char *methode, GrapheRoutier *graphe,
                           size_t *nb_accessibles);

/* Composantes du reseau de fibre disponible, calculees par BFS non oriente.
 * Seules les fibres FIBRE_DISPONIBLE sont parcourues, dans les deux sens.
 * Chaque site appartient a une seule composante ; un site isole en forme une.
 * Chaque TableauSites contient des copies des sites de sa composante.
 * Les composantes suivent l'ordre des premiers sites non visites du graphe.
 * Graphe vide : tableau alloue et *nb_composantes = 0.
 * NULL si argument invalide, extremite absente du tableau de sites ou echec
 * d'allocation. nb_composantes est obligatoire et remis a zero en cas d'echec.
 * Le graphe original reste inchange. Liberation avec la fonction ci-dessous. */
TableauSites *get_composantes_connexes(const GrapheFibre *graphe, size_t *nb_composantes);

/* Libere chaque tableau de sites, puis le tableau de composantes ; accepte NULL. */
void composantes_connexes_liberer(TableauSites *composantes, size_t nb_composantes);

/* Complement de get_sites_accessibles : sites qu'aucune caserne ne peut
 * atteindre. Memes arguments, regles de parcours et gestion memoire.
 * Sans caserne, tous les sites sont non atteignables. Ordre du tableau de sites. */
Site *get_sites_non_accessibles(const Site *casernes, size_t nb_casernes,
                               const char *methode, GrapheRoutier *graphe,
                               size_t *nb_non_accessibles);

/* Sites sans aucun arc utilisable entrant NI sortant dans le reseau routier.
 * Une boucle utilisable compte comme un arc incident : son site n'est pas isole.
 * Les routes fermees sont ignorees ; les travaux restent franchissables. */
Site *get_sites_isoles_routier(const GrapheRoutier *graphe, size_t *nb_isoles);

/* Sites sans aucune fibre FIBRE_DISPONIBLE incidente (une boucle compte aussi).
 * Pour les deux fonctions d'isolement : copies dans l'ordre des sites,
 * extremites NULL/etrangeres ignorees, graphe original inchange.
 * Retour alloue meme si le resultat est vide ; liberer avec free().
 * Le compteur est obligatoire, remis a zero sur erreur ; retour NULL sur erreur. */
Site *get_sites_isoles_fibre(const GrapheFibre *graphe, size_t *nb_isoles);

#endif //PROJET_GRAPHE_EFFREI_ACCESSIBILITE_H
