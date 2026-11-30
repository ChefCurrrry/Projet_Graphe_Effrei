#ifndef DONNEES_H
#define DONNEES_H

#include "graphe.h"

/* Charger les sites depuis un chemin relatif ou absolu, en deux passages.
 * En-tete : id,nom,type,longitude,latitude. Commentaires '#' et lignes vides
 * ignores ; champs entre guillemets acceptes sur une seule ligne.
 * Renvoie uniquement le tableau Site*, et ecrit sa taille dans *nb_sites.
 * nb_sites est obligatoire et vaut zero en cas d'echec (retour NULL et erreur
 * sur stderr). Un fichier valide sans site donne un pointeur non NULL et n=0.
 * Le resultat appartient a l'appelant : l'affecter a un TableauSites local
 * initialise a zero, puis le liberer avec free(tableau.sites). */
Site *sites_charger_csv(const char *chemin, size_t *nb_sites);

/* Meme principe : retourner seulement les liaisons et renseigner leur nombre.
 * Les sites doivent deja etre charges. u et v referencent ce meme tableau de
 * sites, qui doit rester vivant et ne pas etre deplace pendant leur utilisation.
 * Nombres finis non negatifs et statuts connus obligatoires.
 * Les routes u->v sont uniques ; les fibres u--v sont uniques dans les deux sens.
 * En cas d'erreur : NULL et nombre=0 ; fichier vide valide : non-NULL et nombre=0.
 * Liberer les tableaux de liaisons avec free(), avant celui des sites. */
Route *routes_charger_csv(const char *chemin, const TableauSites *sites, size_t *nb_routes);
Fibre *fibres_charger_csv(const char *chemin, const TableauSites *sites, size_t *nb_fibres);

#endif
