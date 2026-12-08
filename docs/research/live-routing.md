# Live : routage MIDI et MPE

**Version de Live** : 12 Suite. **Système** : macOS 26.5.1, Apple Silicon.

## Test 1 : VST3, MIDI simple
1. Piste MIDI A : insérer **Clavion (VST3)**. Fenêtre du plugin : « Load test pattern ».
2. Piste MIDI B : insérer un instrument (par exemple Drift). **MIDI From** = piste A, puis **Clavion** dans le second menu. **Monitor** = In.
3. Lancer la lecture.

| Vérification | Résultat |
|---|---|
| B joue l'arpège de do majeur en croches, calé sur le tempo | |
| « note-ons sent » augmente dans la fenêtre du plugin | |
| Arrêt : aucune note bloquée | |
| Boucle d'arrangement active : aucune note bloquée au point de bouclage | |
| Changement de tempo pendant la lecture : reste calé | |
| Sauvegarde puis réouverture du set : le motif est conservé | |
| Canal de sortie changé (combo) : B reçoit toujours (Live ignore le canal ?) | |

## Test 2 : AU
Même test avec **Clavion (AU)**. La piste apparaît-elle dans MIDI From ? Le MIDI arrive-t-il ?

| Vérification | Résultat |
|---|---|
| AU proposé comme source dans MIDI From | |
| Notes reçues | |

## Test 3 : MPE (plus tard, M4)
Vérifier que le pitch bend et la pression par canal passent par MIDI From vers un instrument MPE (activer MPE sur l'instrument de destination).

## Conclusion
(à remplir)
