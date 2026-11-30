# Projet_Graphe_Effrei

Projet de théorie des graphes (ING-APP1-BDML) : **Novapolis Résilience**, en C.

## Compiler et lancer les tests

```bash
make test
```

Ou dans CLion : ouvrir le dossier (CMakeLists.txt), puis lancer la cible `tests`.

## Organisation

| Fichier | Contenu |
|---|---|
| `src/graphe.h`, `src/graphe.c` | Graphe orienté valué : listes de successeurs, matrice d'adjacence, liste d'arcs |
| `src/chemins.h`, `src/chemins.c` | Plus courts chemins : Dijkstra (tas binaire), reconstruction du chemin |
| `src/tests.c` | Tests (exemples du cours et de l'ancien projet) |

## Avancement

- [x] Étape 1 : structure de graphe et Dijkstra
- [ ] Étape 2 : lecture et validation des CSV
- [ ] Étape 3 : BFS / DFS, accessibilité
- [ ] Étape 4 : Bellman-Ford, Floyd-Warshall, itinéraires
- [ ] Étape 5 : circuits absorbants
- [ ] Étape 6 : fibre, Kruskal, Prim, Union-Find
- [ ] Étape 7 : scénarios et indicateurs de résilience
- [ ] Étape 8 : interface en ligne de commande
- [ ] Étape 9 : jeux de données, générateur, benchmarks
