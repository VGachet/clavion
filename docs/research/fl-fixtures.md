# Capture de fixtures golden dans FL Studio

Scripts : `tools/fl-scripts/` (à copier dans le dossier utilisateur « Piano roll scripts » de FL).

## Procédure
1. Nouveau projet FL. Noter le PPQ et la version de FL.
2. Piano roll vide → Tools → Scripting → **Clavion Fixture Input** → choisir le jeu (strum_chords, quantize_offgrid…) → OK.
3. Appliquer l'outil à tester (par exemple Alt+S) avec des paramètres notés précisément.
4. Tools → Scripting → **Clavion Dump Notes** → OK. Copier la sortie du journal (fenêtre Script output, onglet debug log `[?]` à confirmer).
5. Enregistrer dans `tests/golden/fl-2026/<outil>/<cas>.jsonl`, avec en tête de fichier les paramètres utilisés (ligne `#params`).
6. Rejouer aussi **Clavion Dump Notes** juste après l'étape 2 (l'entrée), pour vérifier le générateur.

Les sorties obtenues ainsi sont des **mesures** du comportement de FL (données factuelles produites par nous) : elles peuvent aller dans le repo. Ne jamais y mettre de fichier `.fsc` ou de preset fourni avec FL.

## Format `.jsonl`
Une ligne d'en-tête `{"ppq":…,"count":…,"sel":[start,end],"ts":[num,den]}`, puis une ligne par note :
`{"t":time,"l":length,"k":key,"v":vel,"r":rel,"p":pan,"x":modX,"y":modY,"f":fine,"c":color,"rep":repeats,"g":group,"s":slide,"o":porta,"m":muted,"sel":selected}`
