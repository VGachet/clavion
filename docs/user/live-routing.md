# Tester Clavion dans Ableton Live (build M0)

1. Compiler (voir README). Le VST3 et l'AU sont copiés dans `~/Library/Audio/Plug-Ins/`.
2. Live → Réglages → Plug-ins : activer « Use VST3 Plug-in System Folders » et « Use Audio Units », puis **Rescan**.
3. Créer une **piste MIDI A** et y glisser **Clavion** (Plug-ins → Clavion).
4. Créer une **piste MIDI B** avec un instrument (Drift, Wavetable…).
5. Piste B, section I/O : **MIDI From** = « A », puis « Clavion » dans le second menu. **Monitor** = « In ».
6. Lancer la lecture : B joue l'arpège de test.

La fenêtre de Clavion affiche la position, le tempo et le nombre de notes envoyées. Le cadre « Keyboard audit » sert à relever les touches que Live laisse passer (docs/research/live-keys.md).

Le canal MIDI de sortie se choisit dans la combo. Live ignore généralement le canal sur une piste qui a « All Channels » en entrée.
