# Format `.fsc` (partition FL Studio)

Objectif : **interopérabilité** (art. L122-6-1 CPI). Importer les partitions et motifs `.fsc` **que l'utilisateur possède** (groove templates, motifs de chop et d'arpège), et éventuellement lire des fixtures.

Méthode : analyser uniquement des fichiers **que l'on crée soi-même** dans FL (File > Save score as), en faisant varier une seule propriété à la fois (une note, puis un pan différent, etc.), et comparer les octets. Aucune décompilation de FL.

## Fichiers de référence à produire (stockés hors git, dans `tests/golden/_raw/`)
| Fichier | Contenu |
|---|---|
| empty.fsc | partition vide |
| one_note.fsc | 1 note C5, t=0, l=1 temps, valeurs par défaut |
| one_note_pan.fsc | idem, pan tout à gauche |
| one_note_vel.fsc | idem, velocity 50 % |
| one_note_fine.fsc | idem, fine pitch +100 cents |
| one_note_color.fsc | idem, couleur 5 |
| two_notes.fsc | 2 notes, temps et touches différents |
| slide_porta.fsc | 1 slide note et 1 note porta |

## Hypothèses (à vérifier)
- Même conteneur d'événements que les projets FL : un identifiant d'un octet, puis une donnée de taille fixe ou de taille variable selon la plage de l'identifiant.
- Les notes sont des enregistrements binaires de taille fixe contenant position, longueur, touche, groupe, fine pitch, release, couleur, pan, velocity, Mod X et Mod Y.

## Résultats
(à remplir)
