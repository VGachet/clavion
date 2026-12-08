# ADR 0002 : moteur temps réel

**Statut** : accepté (2026-12-08)

## Décision
- Le thread de l'interface construit une **RenderList** immuable : événements triés, note-offs avant note-ons au même tick. Il la publie via `RcuBox` (pointeur atomique + libération différée par époque).
- Le thread audio lit la liste sans verrou ni allocation. Le `Scheduler` joue l'intervalle semi-ouvert [début, fin) du bloc :
  - les petits écarts de position de l'hôte (arrondis, rampes de tempo) sont absorbés en reprenant exactement là où le bloc précédent s'arrêtait ;
  - un vrai saut (boucle, déplacement) ou un arrêt relâche toutes les notes ;
  - quand la liste change (compteur `generation`), les notes qui n'ont plus de note-off sont relâchées.
- Les bornes sont décalées d'un epsilon commun pour que le bruit flottant ne fasse pas changer un événement de bloc.

## Vérification
Tests : invariance à la taille de bloc (1 à 8191 échantillons), bouclage, saut, arrêt, gigue, notes orphelines, boucles minuscules. Exécutés aussi sous ThreadSanitizer et AddressSanitizer/UBSan.
