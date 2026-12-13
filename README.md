# Projet_Graphe_Efrei

Projet de théorie des graphes (ING-APP1-BDML) : **Novapolis Résilience**, en C.

## Lancer l'application Novapolis

`src/main.c` est le point d'entree de l'application. Il initialise les trois
structures locales, charge les sites puis les routes et les fibres, affiche
les nombres charges et les sites, puis signale les sites isoles dans chaque
reseau et les sites routiers non atteignables depuis l'ensemble des casernes.
Il libere ensuite les tableaux. Les tests ont leur
propre executable separe.

Depuis la racine du projet, avec GNU Make / MinGW :

```powershell
mingw32-make
.\novapolis.exe "data/petitGraphe/sites.csv" "data/petitGraphe/routes.csv" "data/petitGraphe/fibre.csv"
```

Avec CMake :

```powershell
cmake -S . -B build
cmake --build build --config Debug
.\build\novapolis.exe "data/petitGraphe/sites.csv" "data/petitGraphe/routes.csv" "data/petitGraphe/fibre.csv"
```

Avec un generateur Visual Studio, l'executable est dans `build/Debug/`.
Sous Linux/macOS : `make`, puis `./novapolis` depuis la racine du projet.
Dans CLion : selectionner la cible `novapolis` et fournir les trois chemins CSV
dans les arguments de lancement. Des chemins absolus fonctionnent depuis tout
repertoire. Avec un seul argument, seul le CSV des sites est charge.

Sans argument, le programme charge `sites.csv`, `routes.csv` et `fibre.csv` dans
`data/petitGraphe/`, relatif au repertoire de travail : utiliser la racine comme repertoire de
travail (a regler dans la configuration de lancement CLion).
`--help` affiche l'aide. Un fichier introuvable/invalide produit un code de sortie
d'echec. Le jeu fourni donne 9 sites, 18 arcs routiers et 10 troncons de fibre.
Les DFS et BFS d'accessibilite sont disponibles dans `accessibilite.c`. Les
composantes connexes fibre, les itineraires routiers minimisant le nombre
d'arcs et la detection des cycles orientes y sont aussi disponibles. Les autres
algorithmes, demandes et scenarios restent a implementer.

Sur le petit jeu, le diagnostic affiche zero site isole dans le reseau routier,
Q4 seul isole dans le reseau de fibre, et Q4 non atteignable depuis les casernes.

## Compiler et lancer les tests

Avec CMake (CMake et un compilateur C11 doivent etre installes et accessibles) :

```bash
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Ou avec GNU Make et un compilateur `cc` accessible :

```bash
make test
```

Ou dans CLion : ouvrir le dossier (CMakeLists.txt), puis lancer la cible `tests`.
Sous Windows, le GNU Make fourni avec MinGW peut s'appeler `mingw32-make`.
Le Makefile produit `tests.exe` sous Windows et `tests` sous Linux/macOS.
Les fichiers generes par CMake restent dans `build/`.

Les tests couvrent l'allocation et la liberation des tableaux, la recherche des
sites par identifiant, le sens des routes, la recherche des fibres dans les deux
sens, les sites partages, les collections vides et le chargement des trois CSV,
y compris les sites inconnus, doublons, nombres et statuts invalides.
Les DFS et BFS sont testes sur des branches, cycles, boucles, routes fermees,
departs isoles et une chaine de 1000 sites. L'ordre par niveaux du BFS est verifie.
Un CSV contenant un octet NUL est rejete.
Les composantes fibre sont testees avec des aretes dans les deux sens, cycles,
boucles, liaisons indisponibles, sites isoles, graphe vide et 1000 sites.
Les itineraires BFS sont testes sur des chemins de longueurs differentes,
temps ignores, egalites, fermetures, cycles, destinations inaccessibles,
depart identique a la destination et une chaine de 1000 sites.
La detection de cycles distingue les chemins qui se rejoignent des retours vers
un sommet gris ; elle couvre les parties deconnectees, boucles, cycles de deux
arcs, fermetures, travaux et une chaine de 1000 sites avec ou sans retour.
Les diagnostics distinguent sources, puits, sites isoles et sites non atteignables,
traitent les boucles, statuts et extremites incompletes, et couvrent les graphes
vides, l'absence de casernes ainsi que les erreurs d'arguments.

## Organisation

| Fichier | Contenu |
|---|---|
| `src/main.c` | Point d'entree Novapolis : chargement des CSV, affichage et signalement des sites isoles/non atteignables |
| `src/graphe.h`, `src/graphe.c` | Tableau de sites communs, tableau de routes orientees, tableau de fibres non orientees |
| `src/donnees.h`, `src/donnees.c` | Chargement et validation de sites.csv, routes.csv et fibre.csv depuis leurs chemins |
| `src/accessibilite.h`, `src/accessibilite.c` | Module 1 : accessibilite, composantes fibre, itineraires en nombre d'arcs, cycles et sites isoles/non atteignables |
| `src/chemins.h`, `src/chemins.c` | Ancien Dijkstra et reconstruction : conserves, a adapter, exclus de la compilation actuelle |
| `src/tests.c` | Tests de la nouvelle representation et de sa gestion memoire |

## Utilisation des nouvelles structures

Les sites contiennent uniquement les donnees du CSV. Les routes et les fibres
referencent leurs extremites avec `Site *u` et `Site *v`. Chaque troncon de fibre
est stocke une seule fois ; sa recherche accepte les deux ordres des extremites.

1. Initialiser `TableauSites tableau = {0}`, puis affecter le resultat de
   `sites_charger_csv(chemin, &tableau.nb_sites)` a `tableau.sites` (inclure
   `donnees.h`). Le chargeur retourne uniquement le tableau `Site *`.
2. Initialiser `GrapheRoutier routes = {0}` et `GrapheFibre fibres = {0}` ;
   affecter `&tableau` au champ `sites` de chacun. Charger leurs tableaux avec
   `routes_charger_csv` et `fibres_charger_csv` (exemple ci-dessous).
3. Utiliser `sites_trouver(&tableau, id)`, `routier_trouver_route` et
   `fibre_trouver_troncon`.
4. Appeler `free(fibres.fibres)`, `free(routes.routes)`, puis `free(tableau.sites)`.
   Les structures locales elles-memes n'ont pas a etre liberees.

Les chargeurs retournent uniquement un tableau rempli et renseignent son nombre
d'elements par adresse. Les recherches renvoient un pointeur vers un
element du tableau, ou `NULL` si l'element est absent ou l'argument invalide.
Une liaison fermee ou interdite peut etre retrouvee : le filtrage par statut
appartiendra aux operations et algorithmes qui utilisent le graphe.

Les sites appartiennent a `TableauSites` ; les graphes ne les liberent pas.
Le tableau des sites ne doit pas etre deplace/realloue, ni ses identifiants
modifies, tant que les graphes l'utilisent. Les demandes et les scenarios restent
a implementer ensemble.

## Charger les routes et les fibres

Apres chargement reussi des sites dans `tableau` :

```c
GrapheRoutier routes = {0};
GrapheFibre fibres = {0};
routes.sites = &tableau;
fibres.sites = &tableau;

routes.routes = routes_charger_csv("data/petitGraphe/routes.csv", &tableau, &routes.nb_routes);
if (routes.routes == NULL) {
    free(tableau.sites);
    return EXIT_FAILURE;
}
fibres.fibres = fibres_charger_csv("data/petitGraphe/fibre.csv", &tableau, &fibres.nb_fibres);
if (fibres.fibres == NULL) {
    free(routes.routes);
    free(tableau.sites);
    return EXIT_FAILURE;
}

/* Utiliser les deux reseaux, puis liberer dans cet ordre. */
free(fibres.fibres);
free(routes.routes);
free(tableau.sites);
```

En-tetes : `u,v,temps_normal,temps_pointe,statut` pour les routes et
`u,v,cost,statut` pour la fibre. Les valeurs numeriques doivent etre finies et non
negatives ; les fichiers routiers metier ne contiennent pas de temps negatif.
Les jeux artificiels a couts negatifs seront traites dans les tests d'algorithmes.

Statuts reconnus : `ouverte`, `fermee`, `travaux` pour les routes ; `disponible`,
`interdite`, `en_panne`, `en_travaux` pour la fibre. Tous sont charges : le chargeur
ne filtre pas les liaisons fermees, interdites ou en panne.

Chaque extremite doit correspondre a un identifiant de site deja charge, sinon
le fichier est rejete avec le nom du fichier, la ligne et l'identifiant concerne.
Notre modele conserve un arc par couple ordonne `(u,v)` et un troncon fibre par
paire non orientee : deux routes inverses sont autorisees, deux fibres inverses
sont un doublon et sont rejetees. Un troncon ne cree donc pas deux entrees.

Les conventions CSV, la gestion des fichiers vides et des erreurs sont les memes
que pour les sites : deux passages, aucune modification du fichier, `NULL` et
nombre=0 en cas d'echec, allocations partielles liberees. Les pointeurs `u` et `v`
referencent directement les sites partages, sans les copier ni les recreer.

## Accessibilite par DFS et BFS

`get_accessiblite_DFS(depart_id, &routes)` retourne un resultat alloue sur le tas,
ou NULL si le depart est absent, le graphe invalide ou une allocation echoue.
Le depart compte parmi les accessibles, meme sans route sortante. Le DFS suit
les arcs dans leur sens, ignore les routes fermees et continue si une route a
une extremite NULL. Convention actuelle : les routes en travaux sont passables.

Chaque decouverte ajoute une copie du site aux accessibles et le retire des
non-accessibles par remplacement avec leur dernier element utilise. Les cycles
ne provoquent pas de nouvelle visite. L'ordre des non-accessibles n'est pas
garanti ; l'ordre des accessibles suit le parcours et l'ordre du tableau de routes.
Le graphe original n'est pas modifie. Le petit graphe donne depuis C1 : 8 sites
accessibles, dont C1, et Q4 inaccessible.

Inclure `accessibilite.h` et liberer le resultat ainsi apres utilisation :

```c
Accessibilite *resultat = get_accessiblite_DFS("C1", &routes);
if (resultat != NULL) {
    free(resultat->sites_accessibles);
    free(resultat->sites_non_accessibles);
    free(resultat);
}
```

`site_depart` est emprunte au tableau original : ne pas le liberer separement.
Cette version est recursive et balaie les routes pour chaque site atteint ; les
listes d'adjacence et la gestion de tres grandes profondeurs restent a etudier.
`get_accessiblite_BFS(depart_id, &routes)` retourne le meme type de resultat,
avec les memes regles de parcours et de liberation. Il utilise une file de
pointeurs vers les sites originaux et marque chaque site des sa decouverte.
Les accessibles sont ranges par nombre croissant d'arcs depuis le depart,
sans tenir compte des temps de trajet. Le BFS est iteratif et balaie lui aussi
le tableau des routes pour chaque site atteint.

`get_sites_accessibles(casernes, nb_casernes, methode, &routes, &nombre)`
reutilise ces parcours pour retourner uniquement un tableau de copies des sites
accessibles depuis au moins une des casernes. Chaque site apparait une seule
fois, y compris les casernes de depart. Les casernes sont identifiees par leur
`id` ; chacune doit exister dans le graphe avec le type `caserne`.
`methode` vaut exactement `"BFS"` ou `"DFS"`.

```c
Site casernes[] = { *sites_trouver(routes.sites, "C1"),
                    *sites_trouver(routes.sites, "C2") };
size_t nb_accessibles = 0;
Site *accessibles = get_sites_accessibles(casernes, 2, "BFS", &routes,
                                          &nb_accessibles);
if (accessibles != NULL) {
    for (size_t i = 0; i < nb_accessibles; i++)
        printf("%s\n", accessibles[i].id);
    free(accessibles);
}
```

Cet exemple suppose C1 et C2 presents, comme dans le petit jeu fourni.
Le nombre retourne par le parametre de sortie permet de parcourir le tableau.
Une liste de casernes vide (`NULL, 0`) donne un tableau alloue de taille logique
zero. Une erreur donne NULL et remet le nombre a zero. L'ordre est celui des
decouvertes des parcours successifs ; le BFS de plusieurs casernes ne fournit
pas ici un classement global des distances a la caserne la plus proche.

## Itineraire minimisant le nombre d'arcs

`get_itineraire_min_arcs(depart_id, destination_id, &routes, &nb_sites)`
retourne un tableau de copies des sites, ordonne du depart a la destination,
extremites incluses. Le BFS memorise le predecesseur de chaque site des sa
premiere decouverte, puis remonte ces predecesseurs pour reconstruire le chemin.
Chaque arc compte pour un : les temps normaux et de pointe ne sont pas utilises.

```c
size_t nb_sites_itineraire = 0;
Site *itineraire = get_itineraire_min_arcs("C1", "T1", &routes,
                                         &nb_sites_itineraire);
if (itineraire != NULL) {
    for (size_t i = 0; i < nb_sites_itineraire; i++)
        printf("%s%s", i == 0 ? "" : " -> ", itineraire[i].id);
    printf("\nNombre d'arcs : %zu\n", nb_sites_itineraire - 1);
    free(itineraire);
}
```

Le petit jeu donne C1 -> Q1 -> Q3 -> T1, soit trois arcs. Les routes sont
parcourues dans leur sens ; les routes fermees sont ignorees, celles en travaux
restent franchissables. Les routes dont une extremite est NULL ou etrangere au
tableau de sites sont ignorees. A egalite, l'ordre du tableau de routes determine
le premier chemin decouvert. Le graphe original reste inchange.

Si depart et destination sont identiques, le resultat contient un site et zero
arc. Si la destination est inaccessible, un argument invalide ou une allocation
impossible, le resultat est NULL et le nombre de sites est remis a zero.
Avec les tableaux actuels, le parcours utilise O(n) memoire et prend au plus
O(n * m + n) temps, ou n est le nombre de sites et m le nombre de routes.

## Detection des cycles orientes

`detecter_cycle_oriente(&routes)` renvoie 1 si un cycle oriente existe, 0 sinon
et -1 si le graphe est invalide ou si l'allocation echoue. Un graphe vide ou un
site isole sans boucle ne contient pas de cycle.

```c
int cycle = detecter_cycle_oriente(&routes);
if (cycle == 1)
    printf("Un cycle oriente existe.\n");
else if (cycle == 0)
    printf("Aucun cycle oriente.\n");
else
    fprintf(stderr, "Detection de cycle impossible.\n");
```

Le DFS utilise trois couleurs : blanc pour un site non visite, gris pour un site
du chemin DFS en cours, noir pour un site dont tous les successeurs ont ete
explores. Un arc vers un site gris signale un cycle. Un arc vers un site noir
n'en signale pas a lui seul. La recherche reprend depuis chaque site encore
blanc, pour examiner aussi les parties deconnectees du graphe.

Les routes sont suivies dans leur sens. Les routes fermees ou dont une extremite
est NULL ou etrangere au graphe sont ignorees ; les travaux restent franchissables.
Une boucle A -> A et deux arcs A -> B et B -> A sont des cycles orientes.
Le graphe original reste inchange ; l'appelant n'a aucune allocation a liberer.
Avec les tableaux actuels, le parcours utilise O(n) memoire et au plus
O(n * m + n) temps. Le DFS est recursif : sa profondeur peut atteindre le nombre
de sites, avec les limites de pile correspondantes pour de tres grands graphes.

## Composantes connexes du reseau de fibre

`get_composantes_connexes(&fibres, &nb_composantes)` retourne un tableau de
`TableauSites` : chaque element contient les copies des sites d'une composante
et leur nombre. Le BFS suit les fibres dans les deux sens, avec un tableau de
sites visites commun a tous les parcours. Chaque site appartient a une seule
composante ; un site isole forme une composante a lui seul.

Convention de parcours du reseau disponible : seules les fibres au statut
`FIBRE_DISPONIBLE` sont utilisees. Les fibres interdites, en panne ou en travaux
ne relient pas les composantes. Les couts n'interviennent pas dans ce calcul.
Le graphe original reste inchange.

```c
size_t nb_composantes = 0;
TableauSites *composantes = get_composantes_connexes(&fibres, &nb_composantes);
if (composantes != NULL) {
    for (size_t i = 0; i < nb_composantes; i++) {
        printf("Composante %zu :", i + 1);
        for (size_t j = 0; j < composantes[i].nb_sites; j++)
            printf(" %s", composantes[i].sites[j].id);
        printf("\n");
    }
    composantes_connexes_liberer(composantes, nb_composantes);
}
```

Un graphe vide retourne un tableau alloue avec zero composante ; une erreur
retourne NULL et remet le nombre de composantes a zero. Les extremites des
fibres doivent pointer vers le tableau de sites partage, sinon le graphe est
rejete. Les composantes suivent l'ordre des premiers sites non visites, et
leurs sites suivent l'ordre du BFS. Le petit jeu donne deux composantes :
les huit sites relies et Q4 seul.

La memoire des resultats et du parcours est O(n). Avec le tableau de fibres
actuel, la validation des extremites et les parcours prennent O(n * m + n),
ou n est le nombre de sites et m le nombre de fibres.

## Sites isoles et non atteignables

Les indicateurs du module 1 utilisent les definitions suivantes :

- `get_sites_isoles_routier(&routes, &nombre)` : aucun arc utilisable entrant
  ni sortant. Un site avec seulement des arcs entrants (puits) ou sortants
  (source) n'est pas isole. Les routes fermees sont ignorees ; les travaux
  restent franchissables.
- `get_sites_isoles_fibre(&fibres, &nombre)` : aucune fibre disponible incidente.
  Les fibres interdites, en panne ou en travaux sont ignorees.
- `get_sites_non_accessibles(casernes, nb_casernes, "BFS", &routes, &nombre)` :
  aucun chemin oriente utilisable depuis les casernes fournies. `"DFS"` est
  aussi accepte. Les casernes de depart sont atteignables depuis elles-memes.

Ces fonctions retournent des tableaux de copies dans l'ordre des sites,
a liberer avec `free()`. Un resultat vide est alloue, de taille logique zero.
Une erreur donne NULL et remet le compteur a zero. Les fonctions d'isolement
ignorent les liaisons dont une extremite est NULL ou etrangere au graphe.
Une boucle utilisable compte comme liaison incidente : son site n'est pas isole.

```c
size_t nb_non_accessibles = 0;
Site *non_accessibles = get_sites_non_accessibles(casernes, nb_casernes,
                                                  "BFS", &routes, &nb_non_accessibles);
if (non_accessibles != NULL) {
    for (size_t i = 0; i < nb_non_accessibles; i++)
        printf("Site non atteignable : %s\n", non_accessibles[i].id);
    free(non_accessibles);
}
```

Sans caserne, tous les sites sont non atteignables. L'application utilise toutes
les casernes presentes dans `sites.csv` et affiche leur nombre dans le rapport.
Dans le petit jeu, Q4 possede une route sortante : il n'est pas isole sur la
route, mais aucune caserne ne peut l'atteindre. Il est isole sur la fibre.
Ces notions de degre et d'accessibilite depuis des sources ne constituent pas
un calcul de connexite forte du reseau routier. Les composantes fibre utilisent
la connexite ordinaire du graphe non oriente disponible.

## Charger les sites depuis un chemin

Dans une fonction C, apres inclusion de `donnees.h` :

```c
TableauSites tableau = {0};
tableau.sites = sites_charger_csv("data/petitGraphe/sites.csv", &tableau.nb_sites);
if (tableau.sites == NULL) {
    /* Une erreur indiquant le fichier et, si possible, la ligne a ete affichee. */
    return EXIT_FAILURE;
}

/* tableau.nb_sites vaut 9 ; tableau.sites contient les neuf sites du CSV. */
Site *caserne = sites_trouver(&tableau, "C1");
(void)caserne;

free(tableau.sites); /* Apres les graphes si ceux-ci ont ete crees. */
```

`EXIT_FAILURE` et `free` necessitent `<stdlib.h>`. Un chemin relatif est interprete depuis le
repertoire de travail du programme. Un chemin absolu est egalement accepte ;
sous Windows, on peut ecrire `C:/Projects/.../sites.csv` dans une chaine C.

La fonction `Site *sites_charger_csv(const char *chemin, size_t *nb_sites)` ouvre
le fichier en lecture seule, compte et valide les sites, alloue le tableau,
revient au debut puis remplit les cases. Elle ne cree pas de `TableauSites`.
Elle ecrit le nombre charge dans `*nb_sites`, ferme le fichier et libere toute
allocation partielle en cas d'erreur. En cas d'echec : retour `NULL`, nombre mis
a zero. L'adresse `nb_sites` est obligatoire.

La structure locale est initialisee par `= {0}` ; le chargeur alloue et remplit
le tableau de sites. Partir d'un champ `tableau.sites` vide evite de remplacer
une allocation preexistante sans la liberer. On libere uniquement
`free(tableau.sites)`, car la structure locale n'a pas ete allouee sur le tas.

Format accepte :

- En-tete obligatoire : `id,nom,type,longitude,latitude`.
- Lignes vides et commentaires commencant par `#` ignores.
- Marqueur UTF-8 initial, fins de ligne LF/CRLF et champs cites acceptes.
- Une ligne physique par enregistrement ; moins de 4096 octets par ligne.
- Les octets NUL sont rejetes, meme apres des colonnes apparemment valides.
- Champs cites : une virgule peut faire partie du nom et `""` represente `"`.
- Identifiants uniques ; id, nom et type non vides et tenant dans les structures.
- Coordonnees numeriques finies, avec point decimal, longitude entre -180 et 180
  et latitude entre -90 et 90.

Un fichier contenant uniquement l'en-tete (et des commentaires) donne un nombre
de sites nul et un pointeur non NULL a liberer normalement. Une case memoire est
reservee dans ce cas pour distinguer ce succes du retour NULL en cas d'erreur ;
elle ne represente pas un site et ne doit pas etre parcourue.
Les fichiers de `data/tests/` sont des exemples de test, dont certains sont
volontairement invalides ; ils ne sont pas des jeux de donnees metier.

La migration des algorithmes sera faite separement. Les fichiers `chemins.c/.h`
utilisent encore les anciens types `Graphe` et `Arc` : ne pas les ajouter aux
sources compilees avant leur adaptation. Les anciens tests de ces algorithmes
ont ete remplaces par les tests de la nouvelle API.

## Avancement

- [x] Étape 1 : tableaux de sites, routes et fibres ; creation, recherche et liberation
- [ ] Étape 2 : lecture et validation des CSV (sites, routes et fibre implementes ; demandes et scenarios a faire)
- [x] Étape 3 : module 1, BFS / DFS, casernes, composantes fibre, itineraires en nombre d'arcs, cycles et signalement des sites isoles/non atteignables
- [ ] Étape 4 : adaptation de Dijkstra, Bellman-Ford, Floyd-Warshall, itineraires
- [ ] Étape 5 : circuits absorbants
- [ ] Étape 6 : fibre, Kruskal, Prim, Union-Find
- [ ] Étape 7 : scénarios et indicateurs de résilience
- [ ] Étape 8 : interface en ligne de commande (chargement des trois fichiers disponible)
- [ ] Étape 9 : jeux de données, générateur, benchmarks
